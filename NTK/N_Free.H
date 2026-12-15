//
// Forms free header file for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

/* \file
   N_Free widget . */

#ifndef N_Free_H
#define N_Free_H

#ifndef N_Widget_H
#include "N_Widget.H"
#endif

#define NTK_NORMAL_FREE          1 /**< normal event handling */
#define NTK_SLEEPING_FREE        2 /**< deactivate event handling */
#define NTK_INPUT_FREE           3 /**< accepts NTK_FOCUS events */
#define NTK_CONTINUOUS_FREE      4 /**< repeated timeout handling */
#define NTK_ALL_FREE             5 /**< NTK_INPUT_FREE and NTK_CONTINOUS_FREE */

/** appropriate signature for handle function */
typedef int (*NTK_HANDLEPTR)(N_Widget *, int , float, float, char);

/**
  Emulation of the Forms "free" widget.

  This emulation allows the free demo to run, and appears to be useful for
  porting programs written in Forms which use the free widget or make
  subclasses of the Forms widgets.

  There are five types of free, which determine when the handle function
  is called:

  \li \c NTK_NORMAL_FREE      normal event handling.
  \li \c NTK_SLEEPING_FREE    deactivates event handling (widget is inactive).
  \li \c NTK_INPUT_FREE       accepts NTK_FOCUS events.
  \li \c NTK_CONTINUOUS_FREE  sets a timeout callback 100 times a second and
                             provides an NTK_STEP event. This has obvious
                             detrimental effects on machine performance.
  \li \c NTK_ALL_FREE         same as NTK_INPUT_FREE and NTK_CONTINUOUS_FREE.

*/
class NTK_EXPORT N_Free : public N_Widget {
    NTK_HANDLEPTR hfunc;
    static void step(void *);
protected:
    void draw() NTK_OVERRIDE;
public:
    int handle(int e) NTK_OVERRIDE;
  N_Free(uchar t,int X,int Y,int W,int H,const char *L,NTK_HANDLEPTR hdl);
  ~N_Free();
};

// old event names for compatibility:
#define NTK_MOUSE        NTK_DRAG /**< for backward compatibility */
#define NTK_DRAW         100     /**< for backward compatibility [UNUSED]*/
#define NTK_STEP         101     /**< for backward compatibility */
#define NTK_FREEMEM      102     /**< for backward compatibility [UNUSED]*/
#define NTK_FREEZE       103     /**< for backward compatibility [UNUSED]*/
#define NTK_THAW         104     /**< for backward compatibility [UNUSED]*/

#endif
