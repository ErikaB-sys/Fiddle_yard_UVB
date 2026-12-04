#include "ErrorManager.h"
#include <cassert>

int main()
{
    ErrorManager<3> m;
    m.begin();
    assert(m.snapshot().occupied == 0);
    assert(!m.setError(0x01));
    assert(m.setError(0x16));
    assert(m.setError(0x21));
    assert(m.setError(0x31));
    assert(!m.setError(0x41));
    assert(m.setError(0x22));
    assert(m.getError(1) == 0x22);
    m.clearError(0x20);
    assert(m.snapshot().occupied == 5);
    assert(m.setError(0x41));
    assert(m.getError(1) == 0x41);
    assert(m.getError(3) == 0);
    m.begin();
    assert(m.snapshot().occupied == 0);
    ErrorManager<15> large;
    for (unsigned i = 1; i <= 15; ++i)
        assert(large.setError(static_cast<uint8_t>((i << 4) | 1)));
    assert(large.snapshot().occupied == 0x7FFF);
    large.clearError(0xF0);
    assert(large.snapshot().occupied == 0x3FFF);
    ErrorManager<1> single;
    assert(single.setError(0x11));
    assert(!single.setError(0x21));
}
