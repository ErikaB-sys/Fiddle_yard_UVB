#include "UART.h"
#include "Firmware.h"
#include "Motor.h"
#include "Keyboard.h"
#include "HTTP.h"
#include "CommandRouter.h"
#include "OtaGuard.h"
#include <freertos/task.h>
#include <cstring>

namespace fy {
namespace {
/** @brief Berechnet die zum Nano kompatible CRC-8 (Polynom 0x07).
 * @param id Befehls- oder Antwortkennung als CRC-Startwert.
 * @param data Nutzdatenpuffer.
 * @param length Anzahl der Nutzdatenbytes.
 * @return Berechnete CRC-8.
 */
uint8_t crc8(uint8_t id, const uint8_t* data, size_t length) {
    uint8_t crc = id;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80U) ?
                static_cast<uint8_t>((crc << 1U) ^ 0x07U) :
                static_cast<uint8_t>(crc << 1U);
    }
    return crc;
}

constexpr uint8_t kErrorUnknownCommand = FY_ERROR_LOCATION_UART | 0x03U;
constexpr uint8_t kErrorLength = FY_ERROR_LOCATION_UART | 0x04U;
constexpr uint8_t kErrorInvalidData = FY_ERROR_LOCATION_UART | 0x05U;
constexpr uint8_t kErrorTelegram = FY_ERROR_LOCATION_UART | 0x06U;
constexpr uint8_t kErrorCrc = FY_ERROR_LOCATION_UART | 0x07U;
constexpr uint32_t kPositionUnknown = 0x00007FFFU; // Unbekannte Position gemaess Nano-Protokoll.

#if defined(FY_OTA_BENCH_TEST_ARM) && FY_OTA_BENCH_TEST_ARM
// Nur im expliziten USB-Tischmuster-Build: '!OTA ARM' als eigene
// lokale Terminal-Zeile vor dem unveraenderten BabelFish-Parser abfangen.
bool benchAtLineStart = true;
bool benchLineActive = false;
char benchLine[20]{};
size_t benchLineLength = 0U;

bool handleBenchOtaByte(char c) {
    if (!benchLineActive) {
        if (benchAtLineStart && c == '!') {
            benchLineActive = true;
            benchAtLineStart = false;
            benchLineLength = 0U;
            benchLine[benchLineLength++] = c;
            return true;
        }
        benchAtLineStart = c == '\r' || c == '\n';
        return false;
    }
    if (c == '\r' || c == '\n') {
        benchLine[benchLineLength] = '\0';
        const bool valid = std::strcmp(benchLine, "!OTA ARM") == 0;
        Serial.println();
        if (!valid) {
            Serial.println(F("[OTA] Unbekannter Tischmuster-Befehl"));
        } else if (OtaGuard_armFromBenchSerial()) {
            Serial.println(F("[OTA] BENCH: Freigabe 120 s, Browser /ota"));
        } else {
            Serial.println(F("[OTA] BENCH: Abgelehnt (STOP verriegeln, Treiber AUS, Stillstand)"));
        }
        benchLineActive = false;
        benchAtLineStart = true;
        benchLineLength = 0U;
        return true;
    }
    // Begrenzter Puffer; ueberlange Sonderzeilen koennen keinen Befehl bilden.
    if (benchLineLength + 1U < sizeof(benchLine)) {
        benchLine[benchLineLength++] = c;
    } else {
        benchLine[0] = '?';
    }
    return true;
}
#endif

// Nano-Befehlstabelle unveraendert lassen. MOVE ist eine eigene
// ESP32-Erweiterung; LEFT und RIGHT erhalten keine neue Bedeutung.
constexpr CommandDefinition kMoveDefinition{
    CMD_MOVE, CommandType::EXECUTE, 3U, false
};
/** @brief Sucht die Befehlsdefinition einschliesslich ESP32-MOVE.
 * @param id Befehlskennung.
 * @return Zeiger auf die Definition oder nullptr bei unbekannter Kennung.
 */
const CommandDefinition* lookup(uint8_t id) {
    if (id == CMD_MOVE) return &kMoveDefinition;
    for (size_t i = 0; i < COMMAND_COUNT; ++i)
        if (commandDefinitions[i].id == id) return &commandDefinitions[i];
    return nullptr;
}
} // Anonymer Namensraum

void UART::begin(BringupContext* context) {
    _context = context;
    _errors.begin();
    _babelFish.begin(115200); // ASCII-Eingabe und lokales Echo bleiben erhalten.
    Serial.println(F("Hello my friend"));
    Serial.print(F("FY ESP32: firmware version "));
    Serial.println(FY_FW_VERSION);
    Serial.println(F("FY ESP32: Huginn UART ready; Muninn motor task configured"));
    Serial.println(F("HW3 REF: 01=LONG calibration; 00=SHORT with saved calibration"));
    Serial.println(F("FY ESP32: motor/REF status via STATUS 20 / STATUS 30"));
#if defined(FY_OTA_BENCH_TEST_ARM) && FY_OTA_BENCH_TEST_ARM
    Serial.println(F("[OTA] WARNUNG: TISCHMUSTER-BUILD, NICHT FUER FY-HW!"));
    Serial.println(F("[OTA] USB-Seriell: !OTA ARM <ENTER> fuer 120 s"));
#endif
}

void UART::update() {
    collectSensorSnapshot();
    collectMotorResponses();
    receive();
    collectMotorResponses();
    // Debug-Ausgabe nur auf HTTP-POST-Ereignisse, niemals auf Statuspolling.
    // Einziger Serial-Schreiber bleibt der bestehende UART-Task.
    HTTP_flushTrace();
}

void UART::receive() {
    while (Serial.available() > 0) {
        const char received = static_cast<char>(Serial.read());
#if defined(FY_OTA_BENCH_TEST_ARM) && FY_OTA_BENCH_TEST_ARM
        // Die Ausnahme betrifft nur explizite '!' Zeilen am Zeilenanfang.
        // Alle anderen Bytes gehen wie bisher an BabelFish.
        if (handleBenchOtaByte(received)) continue;
#endif
        BabelFishCommand_t decoded{};
        const BabelFishResult result =
            _babelFish.process(received, decoded);
        if (result == BabelFishResult::NONE) continue;
        if (result == BabelFishResult::INVALID) {
            _errors.setError(kErrorTelegram);
            nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
            sendResponse();
            continue;
        }

        _command = decoded;
        const CommandDefinition* definition = nullptr;
        if (validateCommand(definition)) decodeCommand(*definition);
        sendResponse();
        // Auch bei vielen Eingabezeichen Motorantworten zeitnah verarbeiten.
        collectMotorResponses();
    }
}

bool UART::validateCommand(const CommandDefinition*& definition) {
    definition = lookup(_command.cmd);
    if (definition == nullptr) {
        _errors.setError(kErrorUnknownCommand);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
        return false;
    }
    if (_command.length == 0U ||
        static_cast<uint8_t>(_command.length - 1U) != definition->dataLength) {
        _errors.setError(kErrorLength);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
        return false;
    }
    if (_command.crc != crc8(_command.cmd, _command.data, definition->dataLength)) {
        _errors.setError(kErrorCrc);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_TELEGRAM);
        return false;
    }
    return true;
}

void UART::decodeCommand(const CommandDefinition& definition) {
    switch (definition.type) {
    case CommandType::IMMEDIATE: decodeImmediate(); break;
    case CommandType::EXECUTE:   decodeExecute(); break;
    case CommandType::PRIORITY:  decodePriority(); break;
    default:
        _errors.setError(kErrorUnknownCommand);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
        break;
    }
}

void UART::decodeImmediate() {
    switch (_command.cmd) {
    case CMD_GET_STATUS:    handleGetStatus(); break;
    case CMD_GET_PARAM:     handleGetParam(); break;
    case CMD_GET_ERROR:     handleGetError(); break;
    case CMD_GET_POSITION:  handleGetPosition(); break;
    case CMD_GET_TRACK:     handleGetTrack(); break;
    case CMD_HELP:          handleHelp(); break;
    case CMD_GET_FIRMWARE:  handleGetFirmware(); break;
    default: nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND); break;
    }
}

void UART::decodeExecute() {
    switch (_command.cmd) {
    case CMD_REFERENCE:
        if (_command.data[0] > 0x01U) {
            nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
            return;
        }
        break;
    case CMD_SET_TRACK:
        if (_command.data[0] < 1U || _command.data[0] > 5U) {
            _errors.setError(kErrorInvalidData);
            nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
            return;
        }
        break;
    case CMD_GO:
        // Nano-GO: 55 AA deaktiviert, AA 55 aktiviert den Motortreiber.
        if (!((_command.data[0] == 0x55U && _command.data[1] == 0xAAU) ||
              (_command.data[0] == 0xAAU && _command.data[1] == 0x55U))) {
            nack(FY_ERROR_LOCATION_MOTOR, NackReason::INVALID_PARAMETER);
            return;
        }
        break;
    case CMD_SET_MODE:
        handleSetMode();
        return;
    case CMD_MOVE: {
        MoveRequest request{};
        // Laenge und CRC sind bereits geprueft. Reservierte Flags,
        // ungueltige Mikroschritte und Schrittzahlen ausserhalb 1..10000 ablehnen.
        if (!decodeMovePayload(_command.data, request)) {
            _errors.setError(kErrorInvalidData);
            nack(FY_ERROR_LOCATION_MOTOR, NackReason::INVALID_PARAMETER);
            return;
        }
        break;
    }
    case CMD_LEFT:
    case CMD_RIGHT:
        // Zur Inbetriebnahme dient ESP32-MOVE; Nano-Befehle bleiben unveraendert.
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
        return;
    case CMD_SET_PARAM:
    case CMD_SET_POSITION:
        break;
    default:
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
        return;
    }
    (void)queueMotorCommand(false);
}

void UART::decodePriority() {
    if (_command.cmd != CMD_STOPP) {
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_COMMAND);
        return;
    }
    // Nano-STOP: 55 AA setzt STOP, AA 55 gibt STOP frei.
    if (!((_command.data[0] == 0x55U && _command.data[1] == 0xAAU) ||
          (_command.data[0] == 0xAAU && _command.data[1] == 0x55U))) {
        nack(FY_ERROR_LOCATION_MOTOR, NackReason::INVALID_PARAMETER);
        return;
    }
    (void)queueMotorCommand(true);
}

bool UART::queueMotorCommand(bool priority) {
    if (_context == nullptr ||
        _context->commands == nullptr ||
        (priority && _context->priorityCommands == nullptr)) {
        nack(FY_ERROR_LOCATION_MOTOR, NackReason::NOT_READY);
        return false;
    }
    CommandMessage message{};
    message.id = _command.cmd;
    message.length = _command.length;
    // Die oberen zwei Bits sind fuer HTTP und lokales Keyboard reserviert.
    _nextSequence = (_nextSequence % 0x3FFFFFFFUL) + 1UL;
    message.sequence = _nextSequence;
    memcpy(message.data, _command.data, sizeof(message.data));

    // Freien Zuordnungseintrag vor der Uebergabe an Muninn suchen.
    PendingCommand* slot = nullptr;
    for (auto& pending : _pending)
        if (!pending.active) { slot = &pending; break; }
    if (slot == nullptr) {
        nack(FY_ERROR_LOCATION_UART, NackReason::BUSY);
        return false;
    }
    // STOP verwendet die separate Prioritaetsqueue.
    if (!CommandRouter_enqueue(_context, message, priority)) {
        nack(FY_ERROR_LOCATION_UART, NackReason::BUSY);
        return false;
    }
    slot->sequence = message.sequence;
    slot->id = message.id;
    slot->active = true;
    // ACK/NACK erst nach Rueckmeldung von Muninn senden.
    return true;
}

void UART::collectSensorSnapshot() {
    if (_context == nullptr || _context->sensorSnapshots == nullptr) return;
    uint8_t next = 0U;
    while (xQueueReceive(_context->sensorSnapshots, &next, 0) == pdTRUE) {
        _sensorSnapshot = next;
        _sensorSnapshotValid = true;
    }
}

void UART::collectMotorResponses() {
    if (_context == nullptr || _context->events == nullptr) return;
    MotorEvent event{};
    while (xQueueReceive(_context->events, &event, 0) == pdTRUE) {
        // Motorantwort vor der Ausgabe dem angenommenen Befehl zuordnen.
        PendingCommand* slot = nullptr;
        for (auto& pending : _pending) {
            if (pending.active && pending.sequence == event.sequence &&
                pending.id == event.commandId) {
                slot = &pending;
                break;
            }
        }
        if (slot == nullptr) continue; // Veraltetes oder nicht zuordenbares Motorereignis.
        if (event.responseId != STATUS_ACK && event.responseId != STATUS_NACK)
            continue; // Ungueltiges Ereignis: Eintrag behalten, keine Antwort erfinden.
        if (event.responseId == STATUS_ACK && event.responseData != event.commandId)
            continue;
        slot->active = false;
        setResponse(event.responseId, &event.responseData, 1U);
        sendResponse();
    }
}

void UART::handleGetStatus() {
    switch (_command.data[0]) {
    case STATUS_SELECTOR_SYSTEM: {
        // Bit 0: Keyboard per I2C erreichbar; restliche Bits reserviert.
        const uint8_t data[2]{static_cast<uint8_t>(Keyboard_isAvailable()), 0x00U};
        setResponse(STATUS_System, data, sizeof(data));
        break;
    }
    case STATUS_SELECTOR_REFERENCE: {
        // Referenzstatus von Muninn uebernehmen; echte Referenzierung
        // und gegebenenfalls simulierten Zustand unterscheiden.
        const uint8_t status = Muninn_referenceStatusSnapshot();
        setResponse(STATUS_Reference, &status, 1U);
        break;
    }
    case STATUS_SELECTOR_MOTOR: {
        // Nano STATUS_Motor DATA[0]: Bit 0 = Treiber aktiv,
        // Bit 1 = Bewegung. Huginn fragt nur Muninn-Zustaende ab.
        const uint8_t flags = static_cast<uint8_t>(
            (Muninn_isDriverEnabled() ? 0x01U : 0x00U) |
            (Muninn_isMoving() ? 0x02U : 0x00U));
        // ESP32-Erweiterung: DATA[1] enthaelt MotorState_t zur Abfrage.
        // Es wird kein ungefragtes DONE-Telegramm gesendet.
        const uint8_t data[3]{flags, static_cast<uint8_t>(Muninn_motorState()), 0U};
        setResponse(STATUS_Motor, data, sizeof(data));
        break;
    }
    case STATUS_SELECTOR_SWITCHES: {
        // Nur den von Huginn uebernommenen Snapshot lesen, keine GPIO-Zugriffe.
        collectSensorSnapshot();
        if (!_sensorSnapshotValid) {
            nack(FY_ERROR_LOCATION_UART, NackReason::NOT_READY);
            break;
        }
        setResponse(STATUS_Switches, &_sensorSnapshot, 1U);
        break;
    }
    case STATUS_SELECTOR_NVM: {
        const uint16_t mask = Muninn_nvmStatusSnapshot();
        const uint8_t faults = static_cast<uint8_t>(mask & 0xFFU);
        const uint8_t data[3]{static_cast<uint8_t>(faults != 0U ? 1U : 0U),
                              faults, static_cast<uint8_t>(mask >> 8U)};
        setResponse(STATUS_NVM, data, sizeof(data));
        break;
    }
    case STATUS_SELECTOR_KEYBOARD: {
        // Bit 0: PCF8574 antwortet auf die aktuelle I2C-Adressabfrage.
        const uint8_t data = static_cast<uint8_t>(Keyboard_isAvailable());
        setResponse(STATUS_Keyboard, &data, 1U);
        break;
    }
    default:
        _errors.setError(kErrorInvalidData);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
        break;
    }
}

void UART::handleGetParam() {
    const uint8_t id = _command.data[0];
    uint32_t value = 0U;
    if (!Muninn_getParamSnapshot(id, value)) {
        nack(FY_ERROR_LOCATION_MOTOR, NackReason::NOT_READY);
        return;
    }
    const uint8_t data[4]{id, static_cast<uint8_t>(value),
                          static_cast<uint8_t>(value >> 8U),
                          static_cast<uint8_t>(value >> 16U)};
    setResponse(STATUS_Parameter, data, sizeof(data));
}

void UART::handleGetError() {
    const uint8_t data[4]{
        static_cast<uint8_t>(_errors.snapshot().occupied),
        _errors.getError(0U),
        _errors.getError(1U),
        _errors.getError(2U)
    };
    setResponse(STATUS_Error, data, sizeof(data));
}

void UART::handleGetPosition() {
    // Vier-Byte-Antwort im Little-Endian-Format. Das ESP32-Bench-Flag
    // (Bit 16) kennzeichnet eine simulierte Position in den unteren 16 Bit.
    // Ohne gueltige Bench-Position gilt der bisherige UNKNOWN-Wert.
    const uint32_t value = Muninn_positionSnapshot();
    const uint8_t data[4]{
        static_cast<uint8_t>(value & 0xFFU),
        static_cast<uint8_t>((value >> 8U) & 0xFFU),
        static_cast<uint8_t>((value >> 16U) & 0xFFU),
        static_cast<uint8_t>((value >> 24U) & 0xFFU)
    };
    setResponse(STATUS_Position, data, sizeof(data));
}

void UART::handleGetTrack() {
    if (_command.data[0] != GET_TRACK_OPTION_DEFAULT) {
        _errors.setError(kErrorInvalidData);
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
        return;
    }
    // Von Muninn veroeffentlichter Snapshot, nicht aus GPIOs abgeleitet.
    // DATA: Zielgleis, zuletzt bestaetigtes Gleis, Bewegungsstatus.
    // Gleis 00 mit ERROR: nicht referenziert bzw. kein Gleis bekannt.
    const uint32_t value = Muninn_trackSnapshot();
    const uint8_t data[3]{
        static_cast<uint8_t>(value & 0xFFU),
        static_cast<uint8_t>((value >> 8U) & 0xFFU),
        static_cast<uint8_t>((value >> 16U) & 0xFFU)
    };
    setResponse(STATUS_Track, data, sizeof(data));
}

void UART::handleHelp() { setResponse(STATUS_Help, HELP_RESPONSE); }
void UART::handleGetFirmware() { setResponse(STATUS_Firmware, FW_RESPONSE); }

void UART::handleSetMode() {
    const bool valid =
        (_command.data[0] == 0x55U && _command.data[1] == 0xAAU) ||
        (_command.data[0] == 0xAAU && _command.data[1] == 0x55U);
    if (!valid) {
        nack(FY_ERROR_LOCATION_UART, NackReason::INVALID_PARAMETER);
        return;
    }
    // Betriebsartenwechsel benoetigt die abgestimmte Keyboard-/Motorlogik.
    // Bis zur Implementierung keinen Erfolg bestaetigen.
    nack(FY_ERROR_LOCATION_UART, NackReason::NOT_READY);
}

void UART::ack(uint8_t cmd) {
    setResponse(STATUS_ACK, &cmd, 1U);
}
void UART::nack(uint8_t location, NackReason reason) {
    const uint8_t data = static_cast<uint8_t>(
        (location & FY_ERROR_LOCATION_MASK) |
        (static_cast<uint8_t>(reason) & FY_ERROR_TYPE_MASK));
    setResponse(STATUS_NACK, &data, 1U);
}

void UART::setResponse(uint8_t id, const uint8_t* data, uint8_t length) {
    if (length > MAX_RESPONSE_LENGTH) length = MAX_RESPONSE_LENGTH;
    _response.id = id;
    _response.length = length;
    _response.container = ResponseContainer::Data;
    _response.string = nullptr;
    if (length != 0U && data != nullptr) memcpy(_response.data, data, length);
    _response.responsePending = true;
}
void UART::setResponse(uint8_t id, const char* text) {
    _response.id = id;
    _response.length = 0U;
    _response.container = ResponseContainer::String;
    _response.string = text;
    _response.responsePending = true;
}

void UART::sendResponse() {
    if (!_response.responsePending) return;
    Serial.write(_response.id);
    if (_response.container == ResponseContainer::String) {
        const size_t length = _response.string ? strlen(_response.string) : 0U;
        for (size_t i = 0; i < length; ++i)
            Serial.write(static_cast<uint8_t>(_response.string[i]));
        Serial.write(crc8(_response.id,
            reinterpret_cast<const uint8_t*>(_response.string), length));
    } else {
        for (uint8_t i = 0; i < _response.length; ++i)
            Serial.write(_response.data[i]);
        Serial.write(crc8(_response.id, _response.data, _response.length));
    }
    _response.responsePending = false;
}

/** @brief Fuehrt die UART-Verarbeitung zyklisch auf Huginn aus.
 * @param arg Zeiger auf BringupContext.
 */
void Huginn_uartTask(void* arg) {
    UART uart;
    uart.begin(static_cast<BringupContext*>(arg));
    for (;;) {
        uart.update();
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

BaseType_t Huginn_startUART(BringupContext* context) {
    return xTaskCreatePinnedToCore(
        Huginn_uartTask, "Huginn_UART", 6144,
        context, 2, nullptr, CORE_HUGINN);
}
} // namespace fy
