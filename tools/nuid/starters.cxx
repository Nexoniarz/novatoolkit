//
// The start page's starting points.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Each is a design in the format of .fl files, without its first lines. To change
// one: open it in NUID, edit it, save it, and put the file's text here.
//

#include "workspace.h"

const Nuid_Starter nuid_starters[] = {
{ "Computer apps", "App with a sidebar", "Places on the left, a page on the right", "N_Nav", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {My app}
    open xywh {0 0 960 640} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 960 640} type HORIZONTAL margin {16 16 16 16} gap 16 resizable fixed_size_tuples {1 0 220}
    } {
      N_Nav places {
        xywh {0 0 220 600} 
      }
      N_Flex {} {
        open xywh {0 0 700 600} type VERTICAL gap 12  fixed_size_tuples {4 0 36 1 24 2 36 4 40}
      } {
        N_Box {} {
          label {Overview}
          xywh {0 0 200 36} labelfont 1 labelsize 22 align 20
        }
        N_Box {} {
          label {What this page is about}
          xywh {0 0 200 24} align 20
        }
        N_Search_Input search {
          xywh {0 0 400 36} 
        }
        N_Data_View list {
          xywh {0 0 700 400} 
        }
        N_Flex {} {
          open xywh {0 0 700 36} type HORIZONTAL gap 8  fixed_size_tuples {2 1 100 2 110}
        } {
          N_Box {} {
            xywh {0 0 10 10} 
          }
          N_Button remove_button {
            label {Delete}
            xywh {0 0 100 36} 
          }
          N_Button new_button {
            label {New}
            xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17
          }
        }
      }
    }
  }
}
)fl" },

{ "Computer apps", "Dialog", "A question with fields and two buttons", "N_Window", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 1
}
Function {} {open
} {
  N_Window dialog {
    label {Account}
    open xywh {0 0 440 300} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 440 300} type VERTICAL margin {20 20 20 20} gap 22 resizable fixed_size_tuples {5 0 32 1 24 2 36 3 36 5 40}
    } {
      N_Box {} {
        label {Sign in}
        xywh {0 0 200 32} labelfont 1 labelsize 20 align 20
      }
      N_Box {} {
        label {With the name of your account.}
        xywh {0 0 200 24} align 20
      }
      N_Input name_field {
        label {Name:}
        xywh {0 0 300 36} align 5
      }
      N_Input password_field {
        label {Password:}
        xywh {0 0 300 36} type Secret align 5
      }
      N_Box {} {
        xywh {0 0 10 10} 
      }
      N_Flex {} {
        open xywh {0 0 400 40} type HORIZONTAL gap 8  fixed_size_tuples {2 1 100 2 120}
      } {
        N_Box {} {
          xywh {0 0 10 10} 
        }
        N_Button cancel_button {
          label {Cancel}
          xywh {0 0 100 36} 
        }
        N_Return_Button ok_button {
          label {Sign in}
          xywh {0 0 110 36} color 16 selection_color 16 labelcolor 17
        }
      }
    }
  }
}
)fl" },

{ "Computer apps", "Settings", "Switches and choices in cards", "N_Switch", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 1
}
Function {} {open
} {
  N_Window settings {
    label {Settings}
    open xywh {0 0 560 520} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 560 520} type VERTICAL margin {20 20 20 20} gap 14 resizable fixed_size_tuples {2 0 36 3 40}
    } {
      N_Box {} {
        label {Settings}
        xywh {0 0 200 36} labelfont 1 labelsize 22 align 20
      }
      N_Card {} {
        open xywh {0 0 520 190} 
      } {
        N_Flex {} {
          open xywh {16 16 488 158} type VERTICAL gap 8 resizable fixed_size_tuples {3 0 28 1 36 2 36}
        } {
          N_Box {} {
            label {Look}
            xywh {0 0 200 28} labelfont 1 align 20
          }
          N_Switch dark_switch {
            label {Dark}
            xywh {0 0 200 36} 
          }
          N_Switch motion_switch {
            label {Less motion}
            xywh {0 0 200 36} 
          }
        }
      }
      N_Card {} {
        open xywh {0 0 520 190} 
      } {
        N_Flex {} {
          open xywh {16 16 488 158} type VERTICAL gap 22 resizable fixed_size_tuples {3 0 28 1 36 2 52}
        } {
          N_Box {} {
            label {Files}
            xywh {0 0 200 28} labelfont 1 align 20
          }
          N_Switch backup_switch {
            label {Keep a backup}
            xywh {0 0 200 36} value 1
          }
          N_File_Input folder {
            label {Folder:}
            xywh {0 0 300 48} align 5
          }
        }
      }
      N_Flex {} {
        open xywh {0 0 520 40} type HORIZONTAL gap 8  fixed_size_tuples {1 1 110}
      } {
        N_Box {} {
          xywh {0 0 10 10} 
        }
        N_Button close_button {
          label {Close}
          xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17
        }
      }
    }
  }
}
)fl" },

{ "Computer apps", "Text editor", "A menu bar, a tool bar and the text", "N_Text_Editor", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {Untitled}
    open xywh {0 0 800 600} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 800 600} type VERTICAL gap 0 resizable fixed_size_tuples {2 0 34 1 44}
    } {
      N_Menu_Bar menus {
        open xywh {0 0 800 34} 
      } {
        Submenu {} {
          label {&File}
          open xywh {0 0 100 20} 
        } {
          MenuItem open_item {
            label {&Open...}
            xywh {0 0 36 21} shortcut 0x4006f
          }
          MenuItem save_item {
            label {&Save}
            xywh {0 0 36 21} shortcut 0x40073 divider
          }
          MenuItem quit_item {
            label {&Quit}
            xywh {0 0 36 21} shortcut 0x40071
          }
        }
        Submenu {} {
          label {&Edit}
          open xywh {0 0 100 20} 
        } {
          MenuItem copy_item {
            label {&Copy}
            xywh {0 0 36 21} shortcut 0x40063
          }
          MenuItem paste_item {
            label {&Paste}
            xywh {0 0 36 21} shortcut 0x40076
          }
        }
      }
      N_Flex {} {
        open xywh {0 0 800 44} type HORIZONTAL margin {8 4 8 4} gap 4  fixed_size_tuples {2 0 84 1 84}
      } {
        N_Button open_button {
          label {Open}
          xywh {0 0 100 36} box THIN_UP_BOX
        }
        N_Button save_button {
          label {Save}
          xywh {0 0 100 36} box THIN_UP_BOX
        }
        N_Box {} {
          xywh {0 0 10 10} 
        }
      }
      N_Text_Editor editor {
        xywh {0 0 800 500} 
      }
    }
  }
}
)fl" },

{ "Phones and tablets", "Phone app", "A title, a list and a big button at the thumb", "N_Return_Button", R"fl(snap {
  ver 1
  current_suite Touch
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {My app}
    open xywh {0 0 390 844} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 390 844} type VERTICAL margin {20 24 20 24} gap 14 resizable fixed_size_tuples {3 0 52 1 48 3 56}
    } {
      N_Box {} {
        label {Today}
        xywh {0 0 200 52} labelfont 1 labelsize 28 align 20
      }
      N_Search_Input search {
        xywh {0 0 350 48} textsize 16
      }
      N_Data_View list {
        xywh {0 0 350 500} 
      }
      N_Button add_button {
        label {Add something}
        xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17 labelsize 17
      }
    }
  }
}
)fl" },

{ "Phones and tablets", "Phone app with tabs", "Pages, chosen at the bottom", "N_Tabs", R"fl(snap {
  ver 1
  current_suite Touch
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {My app}
    open xywh {0 0 390 844} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 390 844} type VERTICAL margin {20 24 20 16} gap 14 resizable fixed_size_tuples {2 0 52 2 56}
    } {
      N_Box {} {
        label {Home}
        xywh {0 0 200 52} labelfont 1 labelsize 28 align 20
      }
      N_Card page {
        open xywh {0 0 350 600} 
      } {
      }
      N_Flex {} {
        open xywh {0 0 350 56} type HORIZONTAL gap 8 
      } {
        N_Button home_button {
          label {Home}
          xywh {0 0 100 36} box THIN_UP_BOX type Radio value 1 labelsize 15
        }
        N_Button search_button {
          label {Search}
          xywh {0 0 100 36} box THIN_UP_BOX type Radio labelsize 15
        }
        N_Button me_button {
          label {Me}
          xywh {0 0 100 36} box THIN_UP_BOX type Radio labelsize 15
        }
      }
    }
  }
}
)fl" },

{ "Phones and tablets", "Tablet, two panes", "A list and what is chosen in it, side by side", "N_Tile", R"fl(snap {
  ver 1
  current_suite Touch
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {My app}
    open xywh {0 0 1180 820} resizable type Double visible
  } {
    N_Flex {} {
      open xywh {0 0 1180 820} type HORIZONTAL margin {20 20 20 20} gap 20 resizable fixed_size_tuples {1 0 360}
    } {
      N_Flex {} {
        open xywh {0 0 340 780} type VERTICAL gap 14  fixed_size_tuples {2 0 48 1 48}
      } {
        N_Box {} {
          label {Messages}
          xywh {0 0 200 48} labelfont 1 labelsize 26 align 20
        }
        N_Search_Input search {
          xywh {0 0 340 48} textsize 16
        }
        N_Data_View list {
          xywh {0 0 340 600} 
        }
      }
      N_Card page {
        open xywh {0 0 780 780} 
      } {
        N_Flex {} {
          open xywh {16 16 748 748} type VERTICAL gap 14 resizable fixed_size_tuples {2 0 48 2 52}
        } {
          N_Box {} {
            label {Subject}
            xywh {0 0 200 48} labelfont 1 labelsize 24 align 20
          }
          N_Text_Display text {
            xywh {0 0 700 560} textsize 16
          }
          N_Flex {} {
            open xywh {0 0 700 52} type HORIZONTAL gap 8  fixed_size_tuples {1 1 150}
          } {
            N_Box {} {
              xywh {0 0 10 10} 
            }
            N_Button answer_button {
              label {Answer}
              xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17 labelsize 16
            }
          }
        }
      }
    }
  }
}
)fl" },

{ "Phones and tablets", "One app for every size", "Two panes on wide screens, one on narrow ones", "devices", R"fl(snap {
  ver 1
  current_suite Touch
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {My app}
    open xywh {0 0 900 640} resizable type Double visible
  } {
    N_Split_View split {
      open xywh {0 0 900 640} resizable
    } {
      N_Nav sidebar {
        xywh {0 0 260 640} 
      }
      N_Flex page {
        open xywh {260 0 640 640} type VERTICAL margin {20 20 20 20} gap 14  fixed_size_tuples {1 0 48}
      } {
        N_Flex {} {
          open xywh {0 0 600 48} type HORIZONTAL gap 8  fixed_size_tuples {1 0 90}
        } {
          N_Button back_button {
            label {Back}
            xywh {0 0 100 36} box THIN_UP_BOX
          }
          N_Box {} {
            label {Page}
            xywh {0 0 200 36} labelfont 1 labelsize 24 align 20
          }
        }
        N_Card {} {
          open xywh {0 0 600 520} 
        } {
        }
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Panel", "A bar along an edge: programs, windows, the time", "N_Shell_Window", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 2
}
Function {} {open
} {
  N_Shell_Window panel {
    label {Panel}
    open xywh {0 0 1280 44} resizable shell {2 13 44 0 0 0 0 0} visible
  } {
    N_Flex {} {
      open xywh {0 0 1280 44} type HORIZONTAL margin {6 4 6 4} gap 6 resizable fixed_size_tuples {3 0 110 2 90 3 80}
    } {
      N_Button programs_button {
        label {Programs}
        xywh {0 0 100 36} box THIN_UP_BOX
      }
      N_Box {} {
        xywh {0 0 10 10} 
      }
      N_Box time_label {
        label {12:34}
        xywh {0 0 90 36} labelfont 1
      }
      N_Button power_button {
        label {Leave}
        xywh {0 0 100 36} box THIN_UP_BOX
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Dock", "Floats at the lower edge", "N_Pack", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 2
}
Function {} {open
} {
  N_Shell_Window dock {
    label {Dock}
    open xywh {0 0 420 72} resizable shell {2 2 84 0 0 0 0 12} visible
  } {
    N_Flex {} {
      open xywh {0 0 420 72} type HORIZONTAL margin {14 12 14 12} gap 10 resizable
    } {
      N_Button app_1 {
        label {Files}
        xywh {0 0 100 36} 
      }
      N_Button app_2 {
        label {Web}
        xywh {0 0 100 36} 
      }
      N_Button app_3 {
        label {Mail}
        xywh {0 0 100 36} 
      }
      N_Button app_4 {
        label {Music}
        xywh {0 0 100 36} 
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Launcher", "Type to find a program; above everything", "N_Search_Input", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
Function {} {open
} {
  N_Shell_Window launcher {
    label {Launcher}
    open xywh {0 0 560 420} resizable shell {3 0 0 1 0 0 0 0} visible
  } {
    N_Flex {} {
      open xywh {0 0 560 420} type VERTICAL margin {18 18 18 18} gap 12 resizable fixed_size_tuples {1 0 44}
    } {
      N_Search_Input search {
        xywh {0 0 520 44} textsize 16
      }
      N_Data_View programs {
        xywh {0 0 520 320} 
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Volume or brightness", "Shows a value for a moment", "N_Slider", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 2
}
Function {} {open
} {
  N_Shell_Window osd {
    label {Volume}
    open xywh {0 0 300 76} resizable shell {3 2 0 0 0 0 0 90} visible
  } {
    N_Flex {} {
      open xywh {0 0 300 76} type VERTICAL margin {20 14 20 12} gap 8 resizable fixed_size_tuples {2 0 24 1 14}
    } {
      N_Box caption {
        label {Volume}
        xywh {0 0 260 24} labelfont 1 align 20
      }
      N_Progress level {
        xywh {0 0 260 14} 
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Notification", "In a corner, with an answer", "N_Badge", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 2
}
Function {} {open
} {
  N_Shell_Window note {
    label {Notification}
    open xywh {0 0 380 132} resizable shell {3 9 0 0 0 16 16 0} visible
  } {
    N_Flex {} {
      open xywh {0 0 380 132} type VERTICAL margin {16 16 16 16} gap 8 resizable fixed_size_tuples {2 0 24 2 36}
    } {
      N_Box heading {
        label {New message}
        xywh {0 0 340 24} labelfont 1 align 20
      }
      N_Box body {
        label {Ada: Are you coming today?}
        xywh {0 0 340 30} align 148
      }
      N_Flex {} {
        open xywh {0 0 340 36} type HORIZONTAL gap 8  fixed_size_tuples {2 1 90 2 96}
      } {
        N_Box {} {
          xywh {0 0 10 10} 
        }
        N_Button later_button {
          label {Later}
          xywh {0 0 100 36} box THIN_UP_BOX
        }
        N_Button answer_button {
          label {Answer}
          xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17
        }
      }
    }
  }
}
)fl" },

{ "Parts of a desktop", "Lock screen", "All of the screen, and all keys", "lock", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
Function {} {open
} {
  N_Shell_Window lock {
    label {Lock}
    open xywh {0 0 1280 800} resizable shell {3 15 -1 1 0 0 0 0} visible
  } {
    N_Flex {} {
      open xywh {0 0 1280 800} type VERTICAL margin {40 40 40 40} gap 18 resizable fixed_size_tuples {4 1 110 2 32 3 44 4 28}
    } {
      N_Box {} {
        xywh {0 0 10 10} 
      }
      N_Box time_label {
        label {12:34}
        xywh {0 0 400 100} labelfont 1 labelsize 80
      }
      N_Box day {
        label {Monday, 1 January}
        xywh {0 0 400 32} labelsize 20
      }
      N_Flex {} {
        open xywh {0 0 1280 44} type HORIZONTAL gap 0  fixed_size_tuples {1 1 280}
      } {
        N_Box {} {
          xywh {0 0 10 10} 
        }
        N_Input password {
          xywh {0 0 280 44} type Secret textsize 16
        }
        N_Box {} {
          xywh {0 0 10 10} 
        }
      }
      N_Box hint {
        label {Type your password}
        xywh {0 0 300 28} 
      }
      N_Box {} {
        xywh {0 0 10 10} 
      }
    }
  }
}
)fl" },

{ "Other", "Your own widget", "A class made of other widgets, to use anywhere", "widget_class", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
widget_class My_Widget {open
  xywh {0 0 320 160} type Double position_relative visible resizable
} {
  N_Flex {} {
    open xywh {0 0 320 160} type VERTICAL margin {16 16 16 16} gap 12 resizable fixed_size_tuples {3 0 32 1 36 2 40}
  } {
    N_Box {} {
      label {My widget}
      xywh {0 0 200 32} labelfont 1 labelsize 18 align 20
    }
    N_Input field {
      xywh {0 0 280 36} 
    }
    N_Button button {
      label {Go}
      xywh {0 0 100 36} color 16 selection_color 16 labelcolor 17
    }
  }
}
)fl" },

{ "Other", "Empty window", "Nothing in it", "new", R"fl(snap {
  ver 1
  current_suite ReliefUI
  current_preset 0
}
Function {} {open
} {
  N_Window window {
    label {Window}
    xywh {0 0 640 420} resizable type Double visible
  } {
  }
}
)fl" }
};
const int nuid_starter_count = sizeof(nuid_starters) / sizeof(*nuid_starters);
