/*
 * MUIBasic5 - gadgets of ACE in the windows of screen.c, see runtime/amiga/gadget.c.
 */
#ifndef MB5_GADGET_H
#define MB5_GADGET_H

#include <intuition/intuition.h>
#include "mb5_vm.h"

/* A GADGET statement other than WAIT for this window. Returns an error number. */
int  gad_command(struct Window *w, int word, const struct mb5_arg *a, int count);
/* GADGET(n) and GADGET GETATTR(id,tag) */
int  gad_function(struct mb5_arg *a, int count);

/* A message that did not come from GadTools, or what GadTools has made of it: is it an
 * event of a gadget? */
int  gad_message(const struct IntuiMessage *m);
/* The same message as GadTools wants to have it seen; NULL: it was for GadTools only. To be
 * followed by gad_seen(). */
struct IntuiMessage *gad_filter(struct IntuiMessage *m);
void gad_seen(struct IntuiMessage *filtered);

/* GADGET WAIT: has id been used, 0 for any? If so the event is over. */
int  gad_used(long id);
/* After the first GADGET WAIT the close gadget is an event as well, number 256. */
void gad_wait(void);
int  gad_close_click(void);

/* Before the window closes. */
void gad_forget(struct Window *w);
/* After something was drawn over them. */
void gad_refresh(struct Window *w);
/* All of the window but the gadgets, or NULL: there are none. */
struct Region *gad_outside(struct Window *w);
void gad_end(void);

/* In screen.c: shows at once what was drawn; a gadget was here and is gone. */
void scr_show_now(struct Window *w);
void scr_uncover(struct Window *w, const struct Rectangle *area);

#endif
