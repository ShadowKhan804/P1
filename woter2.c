#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define MAX_SHOWERS 506 /*max capacity of arduidno*/

/*time manegement*/
#define DAY_IN_YEAR 365
#define SEC_IN_MIN 60
#define SEC_IN_HOUR (60*60)

#define MAX_STRING 50/*max string lenght*/

typedef struct shower {
    int year1, month1, day1;
    int year2, month2, day2;
    int lenght[MAX_SHOWERS];
    int count;
} shower;

typedef struct date {
  int day;
  int month;
  int year;
} date;

/* Menu */
void menu(void);
void printChoices(double lMin, double dkkPerL);

/* Arduino handling*/
void fetchArduino(void);
void resetArduino(void);
void arduinoSendt(const char DataBuffer[]);

/* Statistics */
void showStatistics(shower *data, double lMin, double dkkPerL);

/* Time calculations */
void totalTime(int sec);
int periodCalc(shower *data);
int date_before(date d1, date d2);
date tomorrow(date d);
int leapYear(int y);

/* File manegement */
void saveData(shower *data);
void importData(shower *data);

/* Settings */
void changePrice(double *dkkPerL);
void changeWater(double *lMin);

/* Input validation */
void doubleCheck(double *ptr); /*checks if the input for changePrice or changeWater is valid*/

int main(void){
    /*left main basically blank in case it needs room for something important*/
    menu();

    return 0;
}


void menu(void){
    int input = 0, ch;
    double lMin = 9.1, dkkPerL = 0.08; /*change value*/
    shower data = {0};

    while (1){
        printChoices(lMin, dkkPerL);
        while (scanf("%d", &input) != 1 || input <= 0 || input >= 9) {
            printf("Invalid input. Try again: ");

            while ((ch = getchar()) != '\n' && ch != EOF);

            if (ch == EOF)
                return;
        } 
        printf("\n");

        switch(input){
            case 1: 
                fetchArduino(); break;
            case 2: 
                resetArduino(); break;
            case 3: 
                showStatistics(&data, lMin, dkkPerL); break;
            case 4: 
                saveData(&data); break;
            case 5: 
                importData(&data); break;
            case 6: 
                changePrice(&dkkPerL); break;
            case 7: 
                changeWater(&lMin); break;
            case 8: 
                printf("Program ended\n"); return;
            default:
                printf("Illigal");
        }
        printf("\n");
    }
}

void printChoices(double lMin, double dkkPerL){
    printf("======= Smart Shower Menu =======\n\n");
    printf("Select one of the choices below by writing their corosponding number.\n\n");
    printf("1: Fetch arduino shower data.\n");
    printf("2: Reset arduino. (this will delete all data on arduino and give it the current date)\n");
    printf("3: Show statistics.\n");
    printf("4: Save data in txt file.\n");
    printf("5: Import shower data from txt file.\n");
    printf("6: Change water price per liter. Currently at %.2f dkk/liter.\n", dkkPerL);
    printf("7: Change shower water usage per min. currently at %.2f liter/min.\n", lMin);
    printf("8: exit.\n\n");
    printf("Input: ");
}

void fetchArduino(void){
    arduinoSendt("FETCH\n");


}

void resetArduino(void){
    time_t now = time(NULL);         /* Get current time */
    struct tm *t = localtime(&now);  /* Convert to local time structure */
    char str[MAX_STRING];
    
    /* Add 1900 to get the actual year. Add 1, because months start at 0 */
    sprintf(str, "RESET %02d/%02d/%04d\n", t->tm_mday, t->tm_mon + 1, t->tm_year + 1900);

    arduinoSendt(str);
}

/* pretty hardcore stuff, microsoft has some tutorials I stole from:
CreateFile:
https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea
DCB struct:
https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-dcb
and many more
*/
void arduinoSendt(const char DataBuffer[]){
    HANDLE serial;
    DWORD dwBytesToWrite = (DWORD)strlen(DataBuffer);
    DWORD dwBytesWritten = 0;
    BOOL bErrorFlag = FALSE;
    DCB dcbSerialParams = {0}; /* for serial configuration*/

    printf("%s\n", DataBuffer);
        
    serial = CreateFileA(  "COM5",  /*  name of port */
                            GENERIC_READ | GENERIC_WRITE,          /* open for writing */
                            0,      /*  must be opened with exclusive-access */
                            NULL,   /*  default security attributes */
                            OPEN_EXISTING, /*  must use OPEN_EXISTING */
                            0,      /*  not overlapped I/O */
                            NULL ); /*  hTemplate must be NULL for comm devices */
    
    if (serial == INVALID_HANDLE_VALUE) 
    { 
        printf("Terminal failure: Unable to open arduino for write.\n");
        return;
    }

    /* Configure serial communication */
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    /* Retrieve current settings */
    if (!GetCommState(serial, &dcbSerialParams)){
        printf("Error in GetCommState(): %lu\n", GetLastError());
        CloseHandle(serial);
        return;
    }

    /* Modify settings */
    dcbSerialParams.BaudRate = CBR_9600;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;

    /* Disable flow control */
    dcbSerialParams.fOutxCtsFlow = FALSE;
    dcbSerialParams.fOutxDsrFlow = FALSE;
    dcbSerialParams.fOutX = FALSE;
    dcbSerialParams.fInX = FALSE;
    dcbSerialParams.fParity = FALSE;

    /* Apply new settings */
    if (!SetCommState(serial, &dcbSerialParams)){
        printf("Error in SetCommState(): %lu\n", GetLastError());
        CloseHandle(serial);
        return;
    }

    Sleep(2000); /* gives time for the arduino to restart */

    bErrorFlag = WriteFile( 
                serial,          /* open file handle */
                DataBuffer,      /* start of data to write */
                dwBytesToWrite,  /* number of bytes to write */
                &dwBytesWritten, /* number of bytes that were written */
                NULL);           /* no overlapped structure */
    
    if (FALSE == bErrorFlag)
    {
        printf("Terminal failure: Unable to write to file.\n");
    }
    else
    {
        if (dwBytesWritten != dwBytesToWrite)
        {
            /* This is an error because a synchronous write that results in
               success (WriteFile returns TRUE) should write all data as
               requested. This would not necessarily be the case for
               asynchronous writes. */
            printf("Error: dwBytesWritten != dwBytesToWrite\n");
        }
        else
        {
            printf("Wrote successfully.\n");
        }
    }

    /*readFile()*/
    

    CloseHandle(serial);
}


void showStatistics(shower *data, double lMin, double dkkPerL){
    int total_lenght = 0;
    int i = 0;
    double liter = 0, period = 0, cost = 0;

    if(data->count == 0){
        printf("No data to make statistics from\n");
        return;
    }

    for (i = 0; i < data->count; i++){
        total_lenght += data->lenght[i];
    }

    /* Calculate statistics */
    period = periodCalc(data) + 1;
    liter = total_lenght / 60.0 * lMin;
    cost = liter * dkkPerL;

    printf("============== Statistics panel ==============\n\n");
    printf("Start date: %2d/%2d/%4d\n", data->day1, data->month1, data->year1);
    printf("End date: %2d/%2d/%4d\n", data->day2, data->month2, data->year2);
    printf("Period: %.0f days\n", period);

    /* Time statistics */
    printf("\nTotal number of showers: %d\n", data->count);
    printf("Total shower time:");
    totalTime(total_lenght);
    printf("Average shower time:");
    totalTime(total_lenght / data->count);
    printf("Average showers per day: %.2f\n", data->count / period);

    /* Water statistics */
    printf("\nWater flow: %.2f liter/min\n", lMin);
    printf("Total water usage: %.1f liter\n", liter);
    printf("Average water usage per shower: %.1f liter\n", liter / data->count);
    printf("Average water usage per day: %.1f liter\n", liter / period);

    /* Money statistics */
    printf("\nWater price: %.4f dkk/liter\n", dkkPerL);
    printf("Total cost: %.2f dkk\n", cost);
    printf("Average cost per shower: %.2f dkk\n", cost / data->count);
    printf("Estimated quarter cost: %.2f dkk\n", cost / period * DAY_IN_YEAR / 4);
    printf("Estimated half-year cost: %.2f dkk\n", cost / period * DAY_IN_YEAR / 2);
    printf("Estimated yearly cost: %.2f dkk\n", cost / period * DAY_IN_YEAR);
}

void totalTime(int sec){
    int min = 0, hour = 0;

    hour = sec / SEC_IN_HOUR;
    min = sec % SEC_IN_HOUR / SEC_IN_MIN;
    sec = sec % SEC_IN_MIN;
    if (hour != 0){
       printf(" %dh", hour);
    }
    printf(" %dm %ds\n", min, sec);
}

int periodCalc(shower *data){
    int period = 0;
    date current_date, last_date, temp;

    current_date.day = data->day1;
    current_date.month = data->month1;
    current_date.year = data->year1;
    last_date.day = data->day2;
    last_date.month = data->month2;
    last_date.year = data->year2;

    /*switches the dates if they are in the wrong order*/
    if (date_before(last_date, current_date)){
        temp = current_date;
        current_date = last_date;
        last_date = temp;
    }

    while (date_before(current_date, last_date)){
        current_date = tomorrow(current_date);
        period++;
    }

    return period;
}

/* Is date d1 less than date d2 */
int date_before(date d1, date d2){
 return
  (d1.year < d2.year) ||
  (d1.year == d2.year && d1.month < d2.month) ||
  (d1.year == d2.year && d1.month == d2.month && d1.day < d2.day);
}  

date tomorrow(date d){
    int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};

    days[2] += leapYear(d.year);

    if (++d.day > days[d.month]){
        d.day = 1;

        if (++d.month > 12){
            d.month = 1;
            d.year++;
        }
    }
    return d;
}

/* Is y a leapyear */
int leapYear(int y){
  int result;

  if (y % 400 == 0) result = 1;
  else if (y % 100 == 0) result = 0;
  else if (y % 4 == 0) result = 1;
  else result = 0;
    /*if result = 1 then its a leapyear*/
  return result;
}

void saveData(shower *data){
    FILE *ofp;
    int i = 0; 

    if(data->count == 0){
        printf("No data to save\n");
        return;
    }

    ofp = fopen("shower_save_data.txt", "w");
    if (ofp == NULL){
        printf("\nError! Could not open file.\n");
        return;
    }

    fprintf(ofp, "start %2d/%2d/%4d\n", data->day1, data->month1, data->year1);
    fprintf(ofp,"end %2d/%2d/%4d\n", data->day2, data->month2, data->year2);
    fprintf(ofp, "count %d\n", data->count);
    for (i = 0; i < data->count; i++){
        fprintf(ofp, "%lu\n", data->lenght[i]);
    }

    printf("Data saved as shower_save_data.txt\n");

    fclose(ofp);
}

void importData(shower *data){
    shower temp;
    FILE *ifp;
    char input[50];
    int i = 0;

    printf("Input file name: ");

    if (scanf("%49s", input) != 1)
        return;

    ifp = fopen(input, "r");

    if (ifp == NULL){
        printf("\nError! Could not open file.\n");
        return;
    }

    if (fscanf(ifp, " start %2d/%2d/%4d", 
        &temp.day1, &temp.month1, &temp.year1) != 3){
        
        printf("\nError! Could not read start date\n");
        fclose(ifp); return;
    }

    if (fscanf(ifp, " end %2d/%2d/%4d", 
        &temp.day2, &temp.month2, &temp.year2) != 3){
        
        printf("\nError! Could not read end date\n");
        fclose(ifp); return;
    }

    if (fscanf(ifp, " count %d", &temp.count) != 1 || temp.count < 0 || temp.count > MAX_SHOWERS){

        printf("\nError! Invalid shower count\n");
        fclose(ifp); return;
    }

    for (i = 0; i < temp.count; i++){
        if (fscanf(ifp, " %d", &temp.lenght[i]) != 1){
            printf("\nError! Could not read shower data correctly. Failed at line %d\n", i+4);
            fclose(ifp); return;
        }
    }

    *data = temp;

    printf("\nData imported successfully.\n");

    fclose(ifp);
}

void changePrice(double *dkkPerL){
    printf("Write new dkk/liter value: ");
    doubleCheck(dkkPerL);
}

void changeWater(double *lMin){
    printf("Write new liter/min value: ");
    doubleCheck(lMin);
}

void doubleCheck(double *ptr){
    int ch;
    double input;

    while (1){
        if (scanf("%lf", &input) == 1 && input > 0 && input < 100){
            *ptr = input;
            return;
        }
        printf("Invalid input. Try again: ");

        while ((ch = getchar()) != '\n' && ch != EOF);

        if (ch == EOF)
            return;
    }
}