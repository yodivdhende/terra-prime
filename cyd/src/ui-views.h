#ifndef UI_VIEWS
#define UI_VIEWS

/** The views a player can reach from home, each a `UiView` for `uiGo()`. */

void uiViewHome(int arg);
/** `refresh` non-zero reads `api/my/expertise` again, zero redraws what was last read. */
void uiViewExpertise(int refresh);
void uiViewImplants(int arg);
void uiViewMessages(int arg);

#endif
