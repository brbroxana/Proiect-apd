#include <utility.h>
#include <formatio.h>
#include <ansi_c.h>
#include <cvirte.h>		
#include <userint.h>
#include <analysis.h>
#include <ansi_c.h>
#include <utility.h>
#include <userint.h>
#include <math.h>
#include <time.h>
#include "etapa1.h"

// Constants
#define SAMPLE_RATE	     	0
#define NPOINTS			    1
#define FILTER_MEDIERE      1
#define FILTER_ORDIN_1      0
#define MEDIERE             1
#define BASSEL              0
#define WELCH               1
#define GAUSSIN             0
#define WINDOWED_GRAPH      1
#define FILTERED_GRAPH      0
#define RAW_GRAPH           2

static int panelHandle;
static int FreqPanelHandle;

int waveInfo[2]; //waveInfo[0] = sampleRate
				 //waveInfo[1] = number of elements
double sampleRate = 0.0;
int npoints = 0;
double *waveData = 0;

double minVal = 0.0;
double maxVal = 0.0;
double mean = 0.0;
double median = 0.0;
double variance = 0.0;
int idxMin, idxMax, zeroCrossCount;
double *sortedData = NULL; //mediana
int zeroCrossing = 0;//treceri prin 0
int histoBins = 50;//numar coloane histograma
double *histogram = NULL;
double binWidth;//histograma
int start;//secunda de la care incepe graficul
int stop;//secunda la care se opreste graficul

double *filteredData = NULL;//datele filtrate
double *x_axis = NULL;//afisare semnal filtrat timp de o sec

//anvelopa
double *peakLocations;
double *peakAmplitudes;
double *peakSecondDerivatives;

int currentIndex; //Indexul la care ma aflu(1024, 2048...)
double frequencyPeak;// frecventa estimatã pentru spectrul de putere (maxim) din vectorul autoSpectrum
double powerPeak;//valoarea maximã din spectrul de putere (din autoSpectrum)


int main (int argc, char *argv[])
{
	
	if (InitCVIRTE (0, argv, 0) == 0)
		return -1;	/* out of memory */
	if ((panelHandle = LoadPanel (0, "etapa1.uir", MAIN_PANEL)) < 0)
		return -1;
	if ((FreqPanelHandle = LoadPanel (0, "etapa1.uir", FREQ_PANEL)) < 0)
		return -1;
	DisplayPanel (panelHandle);
	RunUserInterface ();
	if (panelHandle > 0)
		DiscardPanel (panelHandle);
	return 0;
}

int CVICALLBACK MainPanelCB (int panel, int event, void *callbackData, int eventData1, int eventData2)
{
	switch(event)
	{
		case EVENT_CLOSE:
				free(waveData);
				free(filteredData);
				QuitUserInterface(0);
			break;
	}
	return 0;
}

int CVICALLBACK OnLoadButtonCB (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	
	switch (event)
	{
		case EVENT_COMMIT:
			//executa script python pentru conversia unui fisierului .wav in .txt
			LaunchExecutable("python main.py");
			
			//astept sa fie generate cele doua fisiere (modificati timpul daca este necesar
			Delay(4);
			
			//incarc informatiile privind rata de esantionare si numarul de valori
			FileToArray("wafeInfo.txt", waveInfo, VAL_INTEGER, 2, 1, VAL_GROUPS_TOGETHER, VAL_GROUPS_AS_COLUMNS, VAL_ASCII);
			sampleRate = waveInfo[SAMPLE_RATE];
			
			npoints = 6 * sampleRate;
			
			//alocare memorie pentru numarul de puncte
			waveData = (double *) calloc(npoints, sizeof(double));
			
			//incarcare din fisierul .txt in memorie (vector)
			FileToArray("waveData.txt", waveData, VAL_DOUBLE, npoints, 1, VAL_GROUPS_TOGETHER, VAL_GROUPS_AS_COLUMNS, VAL_ASCII);
			
			//calculare min si maxim
			MaxMin1D(waveData, npoints, &maxVal, &idxMax, &minVal, &idxMin);
			
			//calcularea mediei
			Variance(waveData, npoints, &mean, &variance);
			
			//calculul medianei
			sortedData = (double *) malloc(npoints * sizeof(double));
			memcpy(sortedData, waveData, npoints * sizeof(double));
			Sort(waveData, npoints, sizeof(double), sortedData);
			if(npoints % 2 == 0)
				median = (sortedData[npoints/2 - 1] + sortedData[npoints/2]) / 2.00;
			else
				median = sortedData[npoints/2];
			free(sortedData);
			
			//numar de treceri prin 0
			for(int i = 0; i< npoints - 1; i++)
				if((waveData[i] <=0 && waveData[i+1] > 0) || (waveData[i] >= 0 && waveData[i+1] < 0))
					zeroCrossing++;
			
			//histograma
			/*histogram = (double *) calloc(histoBins, sizeof(double));
			binWidth = (maxVal - minVal) / histoBins;//imparte intervalul in parti egale
			for(int i = 0; i < npoints; i++){
				int bin = (int)((waveData[i] - minVal) / binWidth);//cate val din fiecare sunt
				if(bin >= 0 && bin < histoBins)
					histogram[bin]++; //cate valori se afla in bin
			}
			*/
			ssize_t histogramArray [npoints];
			double axisArray[npoints];
		
			Histogram(waveData, npoints, minVal, maxVal, histogramArray, axisArray, npoints);
			
			//afisarea valorilor de min si de max
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_MIN, minVal);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_MAX, maxVal);
			
			//afisarea mediei
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_MEAN, mean);
			
			//afisarea dispersiei
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_VARIANCE, (int)sqrt(variance));
			
			//afisarea medianei
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_MEDIAN, median);
			
			//afisarea numarului de treceri prin 0
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_CROSS, zeroCrossing);
			
			//afisare histograma
			//PlotY(panel, MAIN_PANEL_IDC_GRAPH_HISTOGRAM, histogramArray, histoBins, VAL_DOUBLE, VAL_VERTICAL_BAR, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_HISTOGRAM, -1, VAL_IMMEDIATE_DRAW );
			PlotXY(panel, MAIN_PANEL_IDC_GRAPH_HISTOGRAM, axisArray, histogramArray, npoints, VAL_DOUBLE, VAL_SSIZE_T, VAL_VERTICAL_BAR, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_MAGENTA);
			
			int number_of_seconds;//daca afiseaza 1 sau 6 secunde
			GetCtrlVal(panel, MAIN_PANEL_RING_SECONDS, &number_of_seconds);
			if(number_of_seconds == 6)
				//afisare pe grapf
				PlotY(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, waveData, npoints, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			else if(number_of_seconds == 1){
				//luam valoarea introdusa in start [s]
				GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
				//luam valoarea introdusa in stop [s]
				GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
				x_axis = (double *) calloc(sampleRate, sizeof(double));
				for(int i = 0; i < (stop - start) * sampleRate; i++)
				{
					x_axis[i] = start * sampleRate + i;
				}
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, x_axis, waveData, sampleRate, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			}
			break;
	}
	return 0;
}

int CVICALLBACK OnApplyFilterCB (int panel, int control, int event,
								 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int filterType;//mediere(1) sau element de ordin 1(0)
			int windowSize;//dimensiunea ferestrei(mediere)
			double alpha;
			
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, -1, VAL_IMMEDIATE_DRAW);
			//daca e de tip mediere sau cu element de ordin 1
			GetCtrlVal(panel, MAIN_PANEL_RING_FILTER, &filterType);
			
			//Citim dimensiunea ferestrei(pentru mediere)
			GetCtrlVal(panel, MAIN_PANEL_NUM_WINDOW, &windowSize);
			
			//Citim valoarea alpha(pentru element de ordin 1)
			GetCtrlVal(panel, MAIN_PANEL_NUM_ALPHA, &alpha);
			
			//alocam spatiu pentru grafic filtru
			filteredData = (double *) calloc(npoints, sizeof(double));
			//printf("numar este %d", npoints);
			
			//aplicam filtru de selectat
			if(filterType == FILTER_MEDIERE)
			{
				//printf("Applying filter...\n");
    			//printf("Filter type = %d\n", filterType);
   			 	//printf("npoints = %d, windowSize = %d\n", npoints, windowSize);
				//filtru de mediere pe n
				for(int i = 0; i < npoints; i++)
				{
					double sum = 0.0;
					int count = 0;
					for(int j = i - windowSize / 2; j < i + windowSize/2; j++)
					{
						if(j >= 0 && j < npoints)//daca indicele este valid
						{
							sum += waveData[j];
							count++;
						}
					}
					filteredData[i] = sum / count;
				}
			}
			else if(filterType == FILTER_ORDIN_1)
			{
				filteredData[0] = waveData[0];
				for(int i = 1; i < npoints; i++)
				{
					filteredData[i] = (1 - alpha) * filteredData[i-1] + alpha * waveData[i];
				}
			}
			
			//sterg graficul anterior inainte sa-l afisez
			//DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, -1, VAL_IMMEDIATE_DRAW);
			
			//afisare grafic filtrat
			//PlotY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, filteredData, npoints, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			
			//afisare doar o secunda
			
			//luam valoarea introdusa in start [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
			//luam valoarea introdusa in stop [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
			
			x_axis = (double *) calloc(sampleRate, sizeof(double));
			for(int i = 0; i < (stop - start) * sampleRate; i++)
			{
				x_axis[i] = start * sampleRate + i;
			}
			
			int number_of_seconds;//daca afiseaza 1 sau 6 secunde
			GetCtrlVal(panel, MAIN_PANEL_RING_SECONDS, &number_of_seconds);
			if(number_of_seconds == 6)
				PlotY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, filteredData, npoints, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			else if(number_of_seconds == 1)
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, 
					   x_axis, filteredData, sampleRate, 
					   VAL_DOUBLE, VAL_DOUBLE, 
					   VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			
			//skewness
			double skewness_1 = 0.0, skewness_2 = 0.0, skewness = 0.0;
			double kurtosis_1 = 0.0, kurtosis_2 = 0.0, kurtosis = 0.0;
			Moment (filteredData, sampleRate, 3, &skewness_1);
			Moment (filteredData, sampleRate, 2, &skewness_2);
			skewness = skewness_1 / pow(skewness_2, 1.5);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_SKEWNESS, skewness);
			
			//kurtosis
			Moment(filteredData, sampleRate, 4, &kurtosis_1);
			Moment(filteredData, sampleRate, 2, &kurtosis_2);
			kurtosis = kurtosis_1 / pow(kurtosis_2, 2);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_KURTOSIS, kurtosis);
			
			
			//anvelopa
			peakLocations = NULL;
			peakAmplitudes = NULL;
			peakSecondDerivatives = NULL;
			ssize_t numPeaksFound = 0; //numarul de varfuri gasite
			if(peakLocations != NULL){
				FreeAnalysisMem(peakLocations);
				peakLocations = NULL;
			}
			if(peakAmplitudes != NULL){
				FreeAnalysisMem(peakAmplitudes);
				peakAmplitudes = NULL;
			}
			int polarity = 0; //0 pt maxim, 1 pt minim
			double threshold = 1; 
			int initialize = 1;
			ssize_t width = 3;//defalut
			int endOfData = 1;
			int peakError = 0;
			//printf("peakError %d", peakError);
			//printf("numpeakfound %zd", numPeaksFound);
			if(number_of_seconds == 1){
				npoints = sampleRate;
				peakError = PeakDetector(filteredData, npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
				//printf("numpeaksfound %zd", numPeaksFound);
				if(peakError == 0 && numPeaksFound != 0)
					PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			}else if(number_of_seconds == 6){
				npoints = 6 * sampleRate;
				width = 3;
				peakError = PeakDetector(filteredData, npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
				if(peakError == 0 && numPeaksFound != 0)
					PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			}
			polarity = 1;
			if(number_of_seconds == 1){
				npoints = sampleRate;
				peakError = PeakDetector(filteredData, npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
				//printf("numpeaksfound %zd", numPeaksFound);
				if(peakError == 0 && numPeaksFound != 0)
					PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_MAGENTA);
			}else if(number_of_seconds == 6){
				npoints = 6 * sampleRate;
				width = 3;
				peakError = PeakDetector(filteredData, npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
				if(peakError == 0 && numPeaksFound != 0)
					PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_MAGENTA);
			}
			break;
	}
	return 0;
}



int CVICALLBACK OnNextButtonCB (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			start = 0;
			stop = 0;
			//luam valoarea introdusa in start [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
			//luam valoarea introdusa in stop [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
			
			
			if(stop + 1 > 6){
				MessagePopup("Eroare", "Sunetul are doar 6 secunde");
				//start = 5;
				//stop = 6;
				return 0;
			}
			else
			{
				SetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, start + 1);
				SetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, stop + 1);
			}
			int filterType;//mediere(1) sau element de ordin 1(0)
			int windowSize;//dimensiunea ferestrei(mediere)
			double alpha = 0.0;
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, -1, VAL_IMMEDIATE_DRAW);
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, -1, VAL_IMMEDIATE_DRAW);
			//daca e de tip mediere sau cu element de ordin 1
			GetCtrlVal(panel, MAIN_PANEL_RING_FILTER, &filterType);
			
			//Citim dimensiunea ferestrei(pentru mediere)
			GetCtrlVal(panel, MAIN_PANEL_NUM_WINDOW, &windowSize);
			
			//Citim valoarea alpha(pentru element de ordin 1)
			GetCtrlVal(panel, MAIN_PANEL_NUM_ALPHA, &alpha);
			
			//alocam spatiu pentru grafic filtru
			//filteredData = (double *) calloc(npoints, sizeof(double));
			
			//aplicam filtru de selectat
			if(filterType == FILTER_MEDIERE)
			{
				//filtru de mediere pe n
				for(int i = 0; i < npoints; i++)
				{
					double sum = 0.0;
					int count = 0;
					for(int j = i - windowSize / 2; j < i + windowSize/2; j++)
					{
						if(j >= 0 && j < npoints)
						{
							sum += waveData[j];
							count++;
						}
					}
					filteredData[i] = sum / count;
				}
			}
			else if(filterType == FILTER_ORDIN_1)
			{
				filteredData[0] = waveData[0];
				for(int i = 1; i < npoints; i++)
				{
					filteredData[i] = (1 - alpha) * filteredData[i-1] + alpha * waveData[i];
				}
			}
			//afisare doar o secunda
			
			//luam valoarea introdusa in start [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
			//luam valoarea introdusa in stop [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
			if(x_axis != NULL){
				free(x_axis);
				x_axis = NULL;
			}
			x_axis = (double *) calloc(sampleRate, sizeof(double));
			for(int i = 0; i < (stop - start) * sampleRate; i++)
			{
				x_axis[i] = start * sampleRate + i;
			}
			PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, x_axis, &filteredData[(int)(start * sampleRate)], sampleRate, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			PlotXY(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, x_axis, &waveData[(int)(start * sampleRate)], sampleRate, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			//skewness
			double  skewness_1 = 0.0, skewness_2 = 0.0, skewness = 0.0;
			double kurtosis_1 = 0.0, kurtosis_2 = 0.0, kurtosis = 0.0;
			Moment (&filteredData[(int)(start * sampleRate)], sampleRate, 3, &skewness_1);
			Moment (&filteredData[(int)(start * sampleRate)], sampleRate, 2, &skewness_2);
			skewness = skewness_1 / pow(skewness_2, 1.5);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_SKEWNESS, skewness);
			
			//Kurtosis
			Moment(&filteredData[(int)(start * sampleRate)], sampleRate, 4, &kurtosis_1);
			Moment(&filteredData[(int)(start * sampleRate)], sampleRate, 2, &kurtosis_2);
			kurtosis = kurtosis_1 / pow(kurtosis_2, 2);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_KURTOSIS, kurtosis);
			
			//anvelopa
			peakLocations = NULL;
			peakAmplitudes = NULL;
			peakSecondDerivatives = NULL;
			ssize_t numPeaksFound = 0; //numarul de varfuri gasite
			if(peakLocations != NULL){
				FreeAnalysisMem(peakLocations);
				peakLocations = NULL;
			}
			if(peakAmplitudes != NULL){
				FreeAnalysisMem(peakAmplitudes);
				peakAmplitudes = NULL;
			}
			int polarity = 0; //0 pt maxim, 1 pt minim
			double threshold = 1; 
			int initialize = 1;
			ssize_t width = 3;//defalut
			int endOfData = 1;
			int peakError = 0;
			npoints = sampleRate;
			peakError = PeakDetector(&filteredData[(int)(start * sampleRate)], npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
			//printf("numpeaksfound %zd", numPeaksFound);
			if(peakError == 0 && numPeaksFound != 0){
				for(int i = 0; i < numPeaksFound; i++)
					peakLocations[i] += (int)(start * sampleRate);
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			}
			polarity = 1;
			peakError = PeakDetector(&filteredData[(int)(start * sampleRate)], npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
			//printf("numpeaksfound %zd", numPeaksFound);
			if(peakError == 0 && numPeaksFound != 0){
				for(int i = 0; i < numPeaksFound; i++)
					peakLocations[i] += (int)(start * sampleRate);
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_MAGENTA);
			}
			//free(filteredData);
			break;
	}
	return 0;
}

int CVICALLBACK OnPrevButtonCB (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			start = 0;
			stop = 0;
			//luam valoarea introdusa in start [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
			//luam valoarea introdusa in stop [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
			
			if(start -1 < 0){
				MessagePopup("Eroare", "Nu exista secunda -1");
				//SetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, 0);
				//SetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, 1);
				break;
			}else
			{
				SetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, start - 1);
				SetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, stop - 1);
			}
				
			
			int filterType;//mediere(1) sau element de ordin 1(0)
			int windowSize;//dimensiunea ferestrei(mediere)
			double alpha = 0.0;
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, -1, VAL_IMMEDIATE_DRAW);
			DeleteGraphPlot(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, -1, VAL_IMMEDIATE_DRAW);
			//daca e de tip mediere sau cu element de ordin 1
			GetCtrlVal(panel, MAIN_PANEL_RING_FILTER, &filterType);
			
			//Citim dimensiunea ferestrei(pentru mediere)
			GetCtrlVal(panel, MAIN_PANEL_NUM_WINDOW, &windowSize);
			
			//Citim valoarea alpha(pentru element de ordin 1)
			GetCtrlVal(panel, MAIN_PANEL_NUM_ALPHA, &alpha);
			
			//alocam spatiu pentru grafic filtru
			//filteredData = (double *) calloc(npoints, sizeof(double));
			
			//aplicam filtru de selectat
			if(filterType == FILTER_MEDIERE)
			{
				//filtru de mediere pe n
				for(int i = 0; i < npoints; i++)
				{
					double sum = 0.0;
					int count = 0;
					for(int j = i - windowSize / 2; j < i + windowSize/2; j++)
					{
						if(j >= 0 && j < npoints)
						{
							sum += waveData[j];
							count++;
						}
					}
					filteredData[i] = sum / count;
				}
			}
			else if(filterType == FILTER_ORDIN_1)
			{
				filteredData[0] = waveData[0];
				for(int i = 1; i < npoints; i++)
				{
					filteredData[i] = (1 - alpha) * filteredData[i-1] + alpha * waveData[i];
				}
			}
			//free(filteredData);
			//afisare doar o secunda
			
			//luam valoarea introdusa in start [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_START, &start);
			
			//luam valoarea introdusa in stop [s]
			GetCtrlVal(panel, MAIN_PANEL_NUMERIC_STOP, &stop);
			if(x_axis != NULL){
				free(x_axis);
				x_axis = NULL;
			}
			x_axis = (double *) calloc(sampleRate, sizeof(double));
			for(int i = 0; i < (stop - start) * sampleRate; i++)
			{
				x_axis[i] = start * sampleRate + i;
			}
			PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, x_axis, &filteredData[(int)(start * sampleRate)], sampleRate, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
			PlotXY(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, x_axis, &waveData[(int)(start * sampleRate)], sampleRate, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE,VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			//skewness
			double  skewness_1 = 0.0, skewness_2 = 0.0, skewness = 0.0;
			double kurtosis_1 = 0.0, kurtosis_2 = 0.0, kurtosis = 0.0;
			Moment (&filteredData[(int)(start * sampleRate)], sampleRate, 3, &skewness_1);
			Moment (&filteredData[(int)(start * sampleRate)], sampleRate, 2, &skewness_2);
			skewness = skewness_1 / pow(skewness_2, 1.5);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_SKEWNESS, skewness);
			
			//kurtosis
			Moment(&filteredData[(int)(start * sampleRate)], sampleRate, 4, &kurtosis_1);
			Moment(&filteredData[(int)(start * sampleRate)], sampleRate, 2, &kurtosis_2);
			kurtosis = kurtosis_1 / pow(kurtosis_2, 2);
			SetCtrlVal(panel, MAIN_PANEL_IDC_NUM_KURTOSIS, kurtosis);
			
			//anvelopa
			peakLocations = NULL;
			peakAmplitudes = NULL;
			peakSecondDerivatives = NULL;
			ssize_t numPeaksFound = 0; //numarul de varfuri gasite
			if(peakLocations != NULL){
				FreeAnalysisMem(peakLocations);
				peakLocations = NULL;
			}
			if(peakAmplitudes != NULL){
				FreeAnalysisMem(peakAmplitudes);
				peakAmplitudes = NULL;
			}
			int polarity = 0; //0 pt maxim, 1 pt minim
			double threshold = 1; 
			int initialize = 1;
			ssize_t width = 3;//defalut
			int endOfData = 1;
			int peakError = 0;
			npoints = sampleRate;
			peakError = PeakDetector(&filteredData[(int)(start * sampleRate)], npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
			//printf("numpeaksfound %zd", numPeaksFound);
			if(peakError == 0 && numPeaksFound != 0){
				for(int i = 0; i < numPeaksFound; i++)
					peakLocations[i] += (int)(start * sampleRate);
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			}
			polarity = 1;
			peakError = PeakDetector(&filteredData[(int)(start * sampleRate)], npoints, threshold, width, polarity, initialize, endOfData, &numPeaksFound, &peakLocations, &peakAmplitudes, &peakSecondDerivatives);
			//printf("numpeaksfound %zd", numPeaksFound);
			if(peakError == 0 && numPeaksFound != 0){
				for(int i = 0; i < numPeaksFound; i++)
					peakLocations[i] += (int)(start * sampleRate);
				PlotXY(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, peakLocations, peakAmplitudes, numPeaksFound, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_SIMPLE_DOT, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_MAGENTA);
			}
			
			//free(filteredData);
			break;
	}
	return 0;
}

int CVICALLBACK OnNumberOfSecondsCB (int panel, int control, int event,
									 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int secondsCB;
			GetCtrlVal(panel, control, &secondsCB);
			if(secondsCB == 1){
				SetCtrlAttribute(panel, MAIN_PANEL_BUTTON_PREV, ATTR_DIMMED, 0);//butonul prev activ
				SetCtrlAttribute(panel, MAIN_PANEL_BUTTON_NEXT, ATTR_DIMMED, 0);//butonul nexr activ
				SetCtrlAttribute(panel, MAIN_PANEL_NUMERIC_START, ATTR_DIMMED, 0);//butonul start activ
				SetCtrlAttribute(panel, MAIN_PANEL_NUMERIC_STOP, ATTR_DIMMED, 0);//butonul numeric activ
			}else if(secondsCB == 6){
				SetCtrlAttribute(panel, MAIN_PANEL_BUTTON_PREV, ATTR_DIMMED, 1);//butonul prev inactiv
				SetCtrlAttribute(panel, MAIN_PANEL_BUTTON_NEXT, ATTR_DIMMED, 1);//butonul next inactiv
				SetCtrlAttribute(panel, MAIN_PANEL_NUMERIC_START, ATTR_DIMMED, 1);//butonul start inactiv
				SetCtrlAttribute(panel, MAIN_PANEL_NUMERIC_STOP, ATTR_DIMMED, 1);//butonul stop inactiv
			}
			
			if(secondsCB == 1)
				npoints = sampleRate;
			else if(secondsCB == 6)
				npoints = 6*sampleRate;
			
			break;
	}
	return 0;
}

int CVICALLBACK OnFilterButton (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int filterCB;
			GetCtrlVal(panel, control, &filterCB);
			if(filterCB == 1)//mediere
			{
				SetCtrlAttribute(panel, MAIN_PANEL_NUM_ALPHA, ATTR_DIMMED, 1);//butonul alpha inactiv
				SetCtrlAttribute(panel, MAIN_PANEL_NUM_WINDOW, ATTR_DIMMED, 0);//butonul window size activ
			}else if(filterCB == 0)//element de ordin 1
			{
				SetCtrlAttribute(panel, MAIN_PANEL_NUM_WINDOW, ATTR_DIMMED, 1);//butonul window size inactiv
				SetCtrlAttribute(panel, MAIN_PANEL_NUM_ALPHA, ATTR_DIMMED, 0);//butonul alpha activ
			}
			break;
	}
	return 0;
}

int CVICALLBACK OnSaveCB (int panel, int control, int event,
						  void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int bitmapID = 0;
			char fileName[250] = "";
			sprintf(fileName, "D:\\An3-sem1\\Grafice_Salvate-cel-bun\\grafic_filtrat.jpg"); //generare nume fisier 
			GetCtrlDisplayBitmap(panel, MAIN_PANEL_IDC_GRAPH_FILTERED, 1, &bitmapID); 
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100); 
			
			
			sprintf(fileName, "D:\\An3-sem1\\Grafice_Salvate-cel-bun\\grafic_initial.jpg"); //generare nume fisier 
			GetCtrlDisplayBitmap(panel, MAIN_PANEL_IDC_GRAPH_RAW_DATA, 1, &bitmapID); 
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			break;
	}
	return 0;
}

int CVICALLBACK OnFrequencyPanelCB (int panel, int event, void *callbackData,
									int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_GOT_FOCUS:

			break;
		case EVENT_LOST_FOCUS:

			break;
		case EVENT_CLOSE:
			QuitUserInterface(0);
			break;
	}
	return 0;
}

int CVICALLBACK OnSwitchPanelCB (int panel, int control, int event,
								 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			if(panel == panelHandle)
			{
				SetCtrlVal(FreqPanelHandle, FREQ_PANEL_IDC_SWITCH_PANEL, 1);
				DisplayPanel(FreqPanelHandle);
				HidePanel(panel);
			}
			else
			{
				SetCtrlVal(panelHandle, FREQ_PANEL_IDC_SWITCH_PANEL, 0);
				DisplayPanel(panelHandle);
				HidePanel(panel);
			}
			break;
	}
	return 0;
}

int CVICALLBACK TimerOnOffCB (int panel, int control, int event,
							  void *callbackData, int eventData1, int eventData2)
{
	int val;
	switch (event)
	{
		case EVENT_COMMIT:
			GetCtrlVal(panel, FREQ_PANEL_IDC_TIMER_ON_OFF, &val);
			if(val)
			{
				SetCtrlAttribute(panel, FREQ_PANEL_NEXT_BUTTON, ATTR_DIMMED, 1);//butonul next inactiv
				SetCtrlAttribute(panel, FREQ_PANEL_PREV_BUTTON, ATTR_DIMMED, 1);//butonul prev inactiv
				SetCtrlAttribute(panel, FREQ_PANEL_TIMER, ATTR_ENABLED, 1); //setez timerul activ
				currentIndex = 0;
			}
			else
			{
				SetCtrlAttribute(panel, FREQ_PANEL_NEXT_BUTTON, ATTR_DIMMED, 0);//butonul next activ
				SetCtrlAttribute(panel, FREQ_PANEL_PREV_BUTTON, ATTR_DIMMED, 0);//butonul prev activ
				SetCtrlAttribute(panel, FREQ_PANEL_TIMER, ATTR_ENABLED, 0); //setez timerul inactiv
			}
			break;
	}
	return 0;
}
void afisare_spectru(int numberOfElements, double* xArray, double rate, int option, int windowType)
{
	//rate - dimensiune buffer
	//option = 2 - grafic nefiltrat
	//         1 - grafic fereastra
	//         0 - grafic filtru
	WindowConst windowConstants;
	double autoSpectrum[numberOfElements/2];
	double df = 0.0;
	
	double convertedSpectrum[numberOfElements/2];
	
	char unit[14] = "V";
	
	if(windowType == WELCH)
		ScaledWindowEx(xArray, numberOfElements, WELCH, -1, &windowConstants);
	else  if(windowType == GAUSSIN)
		ScaledWindowEx(xArray, numberOfElements, GAUSSIAN, -1, &windowConstants);
	else
		ScaledWindowEx (xArray, numberOfElements, RECTANGLE_, -1, &windowConstants);//netezeste capetele semnalului spre 0
	
	//calculeaza spectrul de putere folosind FFT
	AutoPowerSpectrum(xArray, numberOfElements, 1.0/rate, autoSpectrum, &df);
	
	//cauta varful maxim
	PowerFrequencyEstimate(autoSpectrum, numberOfElements/2, -1, windowConstants, df, 7, &frequencyPeak, &powerPeak);
	
	//Funcþia converteºte spectrul de intrare (care poate fi puterea, amplitudinea sau amplificarea) în formate alternative (linear, logarithmic, dB) ce permit o reprezentare graficã
	SpectrumUnitConversion (autoSpectrum, numberOfElements/2, 0, SCALING_MODE_LINEAR, DISPLAY_UNIT_VRMS, df, windowConstants , convertedSpectrum, unit);
	
	if(option == FILTERED_GRAPH)
	{
		DeleteGraphPlot(FreqPanelHandle, FREQ_PANEL_GRAPH_FILTER_SPECTRUM, -1, VAL_IMMEDIATE_DRAW);
		PlotWaveform(FreqPanelHandle, FREQ_PANEL_GRAPH_FILTER_SPECTRUM, convertedSpectrum, numberOfElements/4, VAL_DOUBLE, 1.0, 0.0, currentIndex, df, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID,  VAL_CONNECTED_POINTS, VAL_BLUE);
		SetCtrlVal(FreqPanelHandle, FREQ_PANEL_FREQUENCYPEAK_FILTER, frequencyPeak);
		SetCtrlVal(FreqPanelHandle, FREQ_PANEL_POWERPEAK_FILTER, powerPeak);
	}
	else if(option == WINDOWED_GRAPH)
	{
		DeleteGraphPlot(FreqPanelHandle, FREQ_PANEL_GRAPH_WINDOW_SPECTRUM, -1, VAL_IMMEDIATE_DRAW);
		PlotWaveform(FreqPanelHandle, FREQ_PANEL_GRAPH_WINDOW_SPECTRUM, convertedSpectrum, numberOfElements/4, VAL_DOUBLE, 1.0, 0.0, currentIndex, df, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID,  VAL_CONNECTED_POINTS, VAL_BLUE);
		SetCtrlVal(FreqPanelHandle, FREQ_PANEL_FREQUENCYPEAK_WINDOW, frequencyPeak);
		SetCtrlVal(FreqPanelHandle, FREQ_PANEL_POWERPEAK_WINDOW, powerPeak);
	}
	else if(option == RAW_GRAPH)
	{
		//afisare pe spectru vector filtrat
		DeleteGraphPlot(FreqPanelHandle, FREQ_PANEL_GRAPH_RAW_DATA_SPECTR, -1, VAL_IMMEDIATE_DRAW);
		PlotWaveform(FreqPanelHandle, FREQ_PANEL_GRAPH_RAW_DATA_SPECTR, convertedSpectrum, numberOfElements/4, VAL_DOUBLE, 1.0, 0.0, currentIndex, df, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID,  VAL_CONNECTED_POINTS, VAL_BLUE);
	}
}

void updateFrequncy(int panel)
{
	int tipFiltru; //1 - Mediere, 0 - Bassel
	int tipFereastra; //1 - Welch, 0 - Gaussin
	int numberOfPoints; //1024 sau 2048 sau 4096
	GetCtrlVal(panel, FREQ_PANEL_IDC_NUMBER_OF_POINTS, &numberOfPoints);
	
	if(currentIndex + numberOfPoints >= npoints)
	{
		currentIndex = 0;
		return;
	}
	double *window = 0;
	double *Xaxis = (double *) calloc(sampleRate, sizeof(double));
	window = (double *)calloc(numberOfPoints, sizeof(double));
	for(int i = 0; i < numberOfPoints; i++)
	{
		window[i] = waveData[currentIndex + i];
		Xaxis[i] = (double)(currentIndex + i);
	}
	
	//afisez graficul datelor nefiltrate pe "Raw Data"
	DeleteGraphPlot(panel, FREQ_PANEL_GRAPH_RAW_DATA, -1, VAL_IMMEDIATE_DRAW);
	PlotXY(panel, FREQ_PANEL_GRAPH_RAW_DATA, Xaxis, window, numberOfPoints, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
	
	//afisez spectrul datelor nefiltrate pe "Raw Data Spectrum"
	afisare_spectru(numberOfPoints, window, sampleRate, RAW_GRAPH, -1);
	
	//SetCtrlVal(panel, FREQ_PANEL_FREQUENCYPEAK_FILTER, frequencyPeak);
	//SetCtrlVal(panel, FREQ_PANEL_POWERPEAK_FILTER, powerPeak);	

	double *filtered = (double *)calloc(numberOfPoints, sizeof(double));
	double *windowed = (double *)calloc(numberOfPoints, sizeof(double));
	
	GetCtrlVal(panel, FREQ_PANEL_BINARYSWITCH_FILTER, &tipFiltru);
	GetCtrlVal(panel, FREQ_PANEL_BINARYSWITCH_WINDOW, &tipFereastra);
	
	//1. FILTRARE (MEDIERE SAU BASSEL)
	if(tipFiltru == MEDIERE)
	{
		for(int i = 0; i < numberOfPoints; i++)
		{
			double sum = 0.0;
			int count = 0;
			for(int j = i - 16 / 2; j < i + 16/2; j++)
			{
				if(j >= 0 && j < numberOfPoints)//daca indicele este valid
				{
					sum += window[j];
					count++;
				}
			}
			filtered[i] = sum / count;
		}
	}
	else if(tipFiltru == BASSEL) //BESSEL de grad 4 si 6 trece jos pentru 1/2 din spectru
	{
		int order;
		GetCtrlVal(panel, FREQ_PANEL_NUM_ORDER, &order);
		
		double cutoffFrequency = sampleRate/4.0; //pragul
		
		Bssl_LPF(window, numberOfPoints, sampleRate, cutoffFrequency, order, filtered);
	}
	//afisare pe grafic filtrat pe "Filtru mediere/Bessel
	DeleteGraphPlot(panel, FREQ_PANEL_GRAPH_FILTER, -1, VAL_IMMEDIATE_DRAW);
	PlotXY(panel, FREQ_PANEL_GRAPH_FILTER, Xaxis, filtered, numberOfPoints, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
	
	//afisare pe spectru grafic filtrat pe "Spectru filtru mediere/Bessel"
	afisare_spectru(numberOfPoints, filtered, sampleRate, FILTERED_GRAPH, -1);
	
	//2. APLICARE FEREASTRA
	//copiem rezultatele filtrate pentru a le putea folosi pentru fereastra
	Copy1D(filtered, numberOfPoints, windowed);
		
	if(tipFereastra == WELCH)
	{
		WelchWin(windowed, numberOfPoints);
		//afisare spectru pe "Welch/Gaussin Spectrum"
		afisare_spectru(numberOfPoints, windowed, sampleRate, WINDOWED_GRAPH, WELCH);
	}
	else if(tipFereastra == GAUSSIN)
	{
		double standardDeviation = numberOfPoints/6.0;
		GaussWin(windowed, numberOfPoints, standardDeviation);
		//afisare spectru pe "Welch/Gaussin Spectrum"
		afisare_spectru(numberOfPoints, windowed, sampleRate, WINDOWED_GRAPH, GAUSSIN);
	}
	//afisare data dupa ferestruire pe "Welch/Gaussin Window"
	DeleteGraphPlot(panel, FREQ_PANEL_GRAPH_WINDOW, -1, VAL_IMMEDIATE_DRAW);
	PlotXY(panel, FREQ_PANEL_GRAPH_WINDOW, Xaxis, windowed, numberOfPoints, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
	//afisare_spectru(numberOfPoints, windowed, sampleRate, WINDOWED_GRAPH, -1);
}

int CVICALLBACK OnTimerCB (int panel, int control, int event,
						   void *callbackData, int eventData1, int eventData2)
{
	int val;
	int numberOfPoints; //1024 sau 2048 sau 4096
	switch (event)
	{
		case EVENT_TIMER_TICK:
			
			GetCtrlVal(panel, FREQ_PANEL_IDC_NUMBER_OF_POINTS, &numberOfPoints);
	
			GetCtrlVal(panel, FREQ_PANEL_IDC_TIMER_ON_OFF, &val);//1-timerul merge, 0-timerul nu merge
			if(!val)
				return 0;
			if(currentIndex + numberOfPoints < npoints)
			{
				updateFrequncy(panel);
			
				currentIndex += numberOfPoints;
			}
			else
				currentIndex = 0;
			break;
	}
	return 0;
}


int CVICALLBACK OnPrevButtonFreq (int panel, int control, int event,
								  void *callbackData, int eventData1, int eventData2)
{
	int numberOfPoints; //1024 sau 2048 sau 4096
	int currentSecond;
	switch (event)
	{
		case EVENT_COMMIT:
			GetCtrlVal(panel, FREQ_PANEL_IDC_NUMBER_OF_POINTS, &numberOfPoints);
			GetCtrlVal(panel, FREQ_PANEL_NUMERIC_SECOND, &currentSecond);
			if(currentIndex - numberOfPoints >= 0)
			{
				currentIndex -= numberOfPoints;
				currentSecond--;
				SetCtrlVal(panel, FREQ_PANEL_NUMERIC_SECOND, currentSecond);
			}
			else
			{
				MessagePopup("Info", "Aceste este inceputul semnalului!");
			}
			updateFrequncy(panel);
			break;
	}
	return 0;
}

int CVICALLBACK OnNextButtonFreq (int panel, int control, int event,
								  void *callbackData, int eventData1, int eventData2)
{
	int numberOfPoints; //1024 sau 2048 sau 4096
	int currentSecond;
	switch (event)
	{
		case EVENT_COMMIT:
			GetCtrlVal(panel, FREQ_PANEL_IDC_NUMBER_OF_POINTS, &numberOfPoints);
			GetCtrlVal(panel, FREQ_PANEL_NUMERIC_SECOND, &currentSecond);
			if(currentIndex + numberOfPoints < npoints)
			{
				currentIndex += numberOfPoints;
				updateFrequncy(panel);
				currentSecond++;
				SetCtrlVal(panel, FREQ_PANEL_NUMERIC_SECOND, currentSecond);
			}
			else
			{
				MessagePopup("Info", "Ai ajuns la sfarsitul semnalului!");
			}
			break;
	}
	return 0;
}

int CVICALLBACK OnSaveButton (int panel, int control, int event,
							  void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int bitmapID = 0;
			char fileName[256] = {0};
			char timeBuff[100] = {0};
			
			//obtinem data si ora curenta
			time_t now = time(NULL);
			struct tm *t = localtime(&now);
			
			//formatare in YYYY-MM-DD_HH-MM-SS
			strftime(timeBuff, sizeof(timeBuff), "%Y-%m-%d_%H-%M-%S", t);
			
			//Salvez grfaicul RAW
			sprintf(fileName, "RawData_%s.jpg", timeBuff);
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_RAW_DATA, 1, &bitmapID);
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			DiscardBitmap(bitmapID); 
			
			//Salvez grafic filtrat
			sprintf(fileName, "Filtered_%s.jpg", timeBuff);
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_FILTER, 1, &bitmapID);
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			DiscardBitmap(bitmapID);
			
			//Salvez spectru cu filtru
			sprintf(fileName, "Spectrum_filtered_%s.jpg", timeBuff);
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_FILTER_SPECTRUM, 1, &bitmapID);
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			DiscardBitmap(bitmapID);
			
			//Salvez grafic cu fereastra
			sprintf(fileName, "Windowed_%s.jpg", timeBuff);
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_WINDOW, 1, &bitmapID);
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			DiscardBitmap(bitmapID);
			
			//Salvez spectru cu fereastra
			sprintf(fileName, "Spectrum_windowed_%s.jpg", timeBuff);
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_WINDOW_SPECTRUM, 1, &bitmapID);
			SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
			DiscardBitmap(bitmapID);
			
			MessagePopup("Succes", "Graficele au fost salvate!");
			break;
	}
	return 0;
}
