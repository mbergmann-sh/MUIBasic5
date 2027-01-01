/*
 * MUIBasic5 - what mb5 --debugger WHERE and a debugger say to each other.
 *
 * mb5 asks, the debugger answers; the program stands still in between. Both
 * are text, so that tests can use files.
 *
 * A question has one line for each thing:
 *   start | step | breakpoint | pause | stop | error | trace | end
 *   line NUMBER FILE             the statement that comes next
 *   error NUMBER TEXT            only after "error"; the program cannot go on
 *   call sub NAME LINE FILE      who has called, the last one first; also
 *                                call gosub LINE FILE, call fn NAME LINE FILE
 *                                and call event NAME LINE FILE
 *   var WHERE NAME VALUE         WHERE is the SUB, or - for the main program
 * "trace" has only its line, "end" nothing: the program is over.
 *
 * An answer has commands with ; in between, the last one says how to go on:
 *   clear                        no breakpoints any more
 *   break LINE FILE
 *   trace 0|1                    follow all lines, as after TRON
 *   go | step | over | out | end
 */
#ifndef MB5_DEBUG_H
#define MB5_DEBUG_H

#ifdef __amigaos__
#include <exec/ports.h>

/* WHERE is the name of a public port. SIGBREAKF_CTRL_E to the task behind
 * mn_ReplyPort asks for a pause. */
struct mb5_debug_message {
    struct Message message;
    const char    *question;
    const char    *answer;      /* stays until the next question; NULL: "go" */
};
#endif

#endif
