#pragma once

namespace universe::interrupts {

/* Installs exception gates for CPU vectors 0 through 31. Does not enable IRQs. */
bool initialize();

}
