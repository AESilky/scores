#include "cmds.h"

#include "cmd_t.h"
#include "shell.h"

#include "rc.h"

#include <stdlib.h>

/////////////////////////////////////////////////////////////////////
// Command processor support
/////////////////////////////////////////////////////////////////////
//
static int _exec_rc_sim(int argc, char** argv, const char* unparsed) {
    if (argc > 1) {
        // The args are the remote code to simulate. Valid codes are -255 to 0 to 255.
        // Negative codes indicate a repeat of the positive code.
        int i = 1;
        // Check the values entered
        while (i < argc) {
            int code = atoi(argv[i]);
            if (code < -255 || code > 255) {
                shell_printf("Remote code value %d must be -255 to 255 (negative indicates a repeat)\n", i);
                return (-1);
            }
            i++;
        }
        // Process the values entered
        i = 1;
        while (i < argc) {
            int code = atoi(argv[i++]);
            rc_handle_code(code);
        }
    }
    else {
        shell_printf("No values entered.\n");
        return (-1);
    }

    return (0);
}


const cmd_handler_entry_t cmd_rc_entry = {
    _exec_rc_sim,
    1,
    "rc",
    "code  ; Simulate RC",
    "Simulate receiving a code from the remote.",
};


void rccmd_modinit() {
    cmd_register(&cmd_rc_entry);
}
