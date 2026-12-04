#pragma once

#include <stdint.h>

/**
 * @file Error.h
 * @brief Projektspezifische Fehlercodes des FY-Controllers.
 *
 * Fehlercode (ein Byte): oberes Halbbyte = Fehlerort, unteres Halbbyte =
 * Fehlerart. 0x00 bedeutet "kein Fehler". Die derzeit definierten Fehlerorte
 * sind UART (0x10), Motor (0x20), Referenzierung (0x30), Sensorik (0x40)
 * und Keyboard (0x50).
 *
 * @note Ein NACK ist eine Befehlsantwort und wird nicht automatisch als
 *       Systemfehler gespeichert. Ein gemeinsamer Fehlerspeicher fuer alle
 *       Module ist ein gesonderter Change (#181).
 */

/** Kein gespeicherter Fehler; zugleich Kennung eines freien Speicherplatzes. */
constexpr uint8_t FY_ERROR_NONE = 0x00;

/** Bitmaske fuer den Fehlerort (oberes Halbbyte). */
constexpr uint8_t FY_ERROR_LOCATION_MASK = 0xF0;
/** Bitmaske fuer die Fehlerart (unteres Halbbyte). */
constexpr uint8_t FY_ERROR_TYPE_MASK     = 0x0F;

/** Kennungen der derzeit vorgesehenen Fehlerorte. */
constexpr uint8_t FY_ERROR_LOCATION_UART      = 0x10;
constexpr uint8_t FY_ERROR_LOCATION_MOTOR     = 0x20;
constexpr uint8_t FY_ERROR_LOCATION_REFERENCE = 0x30;
constexpr uint8_t FY_ERROR_LOCATION_SWITCHES  = 0x40;
constexpr uint8_t FY_ERROR_LOCATION_KEYBOARD  = 0x50;

// Referenzierung: Fehlerort 0x30, Fehlerarten 0x01 bis 0x06.
constexpr uint8_t FY_ERROR_REF_START_FAILED      = 0x31;
constexpr uint8_t FY_ERROR_REF_SENSOR_NOT_FOUND  = 0x32;
constexpr uint8_t FY_ERROR_REF_POSITION_INVALID  = 0x33;
constexpr uint8_t FY_ERROR_REF_TIMEOUT           = 0x34;
constexpr uint8_t FY_ERROR_REF_ABORTED           = 0x35;
constexpr uint8_t FY_ERROR_REF_REQUIRED          = 0x36;
