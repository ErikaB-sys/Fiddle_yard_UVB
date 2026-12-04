#pragma once
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Generischer fluechtiger Fehlerspeicher mit statischer Kapazitaet.
 * @tparam N Anzahl der Speicherplaetze (1 bis 15 unterschiedliche Fehlerorte).
 * @note Fehlerort: oberes Halbbyte; 0x00 kennzeichnet freie Plaetze.
 *       Die Applikation serialisiert alle Zugriffe einschliesslich Snapshot.
 */
template <size_t N>
class ErrorManager
{
    static_assert(N > 0 && N <= 15, "ErrorManager capacity must be 1..15");

public:
    struct Snapshot
    {
        uint8_t errors[N]{};
        uint16_t occupied = 0;
    };

    /** @brief Leert alle Speicherplaetze. */
    void begin()
    {
        for (size_t i = 0; i < N; ++i)
            _errors[i] = 0;
    }

    /** @brief Setzt oder ersetzt einen Fehler desselben Ortes.
     * @param code Fehlerort und Fehlerart.
     * @return true bei Speicherung; false bei Ort 0 oder vollem Speicher.
     */
    bool setError(uint8_t code)
    {
        const uint8_t location = code & 0xF0U;
        if (location == 0U)
            return false;
        for (size_t i = 0; i < N; ++i)
        {
            if ((_errors[i] & 0xF0U) == location)
            {
                _errors[i] = code;
                return true;
            }
        }
        for (size_t i = 0; i < N; ++i)
        {
            if (_errors[i] == 0U)
            {
                _errors[i] = code;
                return true;
            }
        }
        return false;
    }

    /** @brief Loescht nur Eintraege des angegebenen Fehlerortes.
     * @param location Fehlerort im oberen Halbbyte.
     */
    void clearError(uint8_t location)
    {
        location &= 0xF0U;
        if (location == 0U)
            return;
        for (size_t i = 0; i < N; ++i)
            if ((_errors[i] & 0xF0U) == location)
                _errors[i] = 0;
    }

    /** @brief Liest einen Speicherplatz ohne Umordnung.
     * @return Fehlercode oder 0 bei ungueltigem Index.
     */
    uint8_t getError(size_t index) const
    {
        return index < N ? _errors[index] : 0U;
    }

    /** @brief Kopiert Fehlerplaetze und Belegungsmaske zusammen.
     * @note Aufrufer muss konkurrierende Zugriffe ausschliessen.
     */
    Snapshot snapshot() const
    {
        Snapshot result;
        for (size_t i = 0; i < N; ++i)
        {
            result.errors[i] = _errors[i];
            if (_errors[i] != 0U)
                result.occupied |= static_cast<uint16_t>(1U << i);
        }
        return result;
    }

private:
    uint8_t _errors[N]{};
};
