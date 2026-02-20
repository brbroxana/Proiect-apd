/**************************************************************************/
/* LabWindows/CVI User Interface Resource (UIR) Include File              */
/*                                                                        */
/* WARNING: Do not add to, delete from, or otherwise modify the contents  */
/*          of this include file.                                         */
/**************************************************************************/

#include <userint.h>

#ifdef __cplusplus
    extern "C" {
#endif

     /* Panels and Controls: */

#define  FREQ_PANEL                       1       /* callback function: OnFrequencyPanelCB */
#define  FREQ_PANEL_IDC_SWITCH_PANEL      2       /* control type: binary, callback function: OnSwitchPanelCB */
#define  FREQ_PANEL_TEXTMSG               3       /* control type: textMsg, callback function: (none) */
#define  FREQ_PANEL_GRAPH_RAW_DATA_SPECTR 4       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_FILTER_SPECTRUM 5       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_NUM_ORDER             6       /* control type: ring, callback function: (none) */
#define  FREQ_PANEL_GRAPH_FILTER          7       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_WINDOW_SPECTRUM 8       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_WINDOW          9       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_RAW_DATA        10      /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_IDC_NUMBER_OF_POINTS  11      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_IDC_TIMER_ON_OFF      12      /* control type: textButton, callback function: TimerOnOffCB */
#define  FREQ_PANEL_SAVE_BUTTON           13      /* control type: command, callback function: OnSaveButton */
#define  FREQ_PANEL_PREV_BUTTON           14      /* control type: command, callback function: OnPrevButtonFreq */
#define  FREQ_PANEL_NEXT_BUTTON           15      /* control type: command, callback function: OnNextButtonFreq */
#define  FREQ_PANEL_NUMERIC_SECOND        16      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_BINARYSWITCH_FILTER   17      /* control type: binary, callback function: (none) */
#define  FREQ_PANEL_BINARYSWITCH_WINDOW   18      /* control type: binary, callback function: (none) */
#define  FREQ_PANEL_POWERPEAK_FILTER      19      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_FREQUENCYPEAK_FILTER  20      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_POWERPEAK_WINDOW      21      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_TIMER                 22      /* control type: timer, callback function: OnTimerCB */
#define  FREQ_PANEL_FREQUENCYPEAK_WINDOW  23      /* control type: numeric, callback function: (none) */

#define  MAIN_PANEL                       2       /* callback function: MainPanelCB */
#define  MAIN_PANEL_IDC_SWITCH_PANEL      2       /* control type: binary, callback function: OnSwitchPanelCB */
#define  MAIN_PANEL_COMMANDBUTTON         3       /* control type: command, callback function: OnLoadButtonCB */
#define  MAIN_PANEL_BUTTON_PREV           4       /* control type: command, callback function: OnPrevButtonCB */
#define  MAIN_PANEL_BUTTON_NEXT           5       /* control type: command, callback function: OnNextButtonCB */
#define  MAIN_PANEL_NUM_WINDOW            6       /* control type: ring, callback function: (none) */
#define  MAIN_PANEL_RING_FILTER           7       /* control type: ring, callback function: OnFilterButton */
#define  MAIN_PANEL_APPLY                 8       /* control type: command, callback function: OnApplyFilterCB */
#define  MAIN_PANEL_IDC_NUM_KURTOSIS      9       /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_SKEWNESS      10      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_MEAN          11      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_NUM_ALPHA             12      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_NUMERIC_STOP          13      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_NUMERIC_START         14      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_GRAPH_FILTERED    15      /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_IDC_GRAPH_RAW_DATA    16      /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_VARIANCE      17      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_CROSS         18      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_MEDIAN        19      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_MAX           20      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_NUM_MIN           21      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_IDC_GRAPH_HISTOGRAM   22      /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_DECORATION            23      /* control type: deco, callback function: (none) */
#define  MAIN_PANEL_RING_SECONDS          24      /* control type: ring, callback function: OnNumberOfSecondsCB */
#define  MAIN_PANEL_TEXTMSG               25      /* control type: textMsg, callback function: (none) */
#define  MAIN_PANEL_BUTTON_SAVE           26      /* control type: command, callback function: OnSaveCB */


     /* Control Arrays: */

          /* (no control arrays in the resource file) */


     /* Menu Bars, Menus, and Menu Items: */

          /* (no menu bars in the resource file) */


     /* Callback Prototypes: */

int  CVICALLBACK MainPanelCB(int panel, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnApplyFilterCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnFilterButton(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnFrequencyPanelCB(int panel, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnLoadButtonCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnNextButtonCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnNextButtonFreq(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnNumberOfSecondsCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnPrevButtonCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnPrevButtonFreq(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnSaveButton(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnSaveCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnSwitchPanelCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnTimerCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK TimerOnOffCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);


#ifdef __cplusplus
    }
#endif