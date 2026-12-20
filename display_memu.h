//display_memu.h
#include "types.h"

#define ADMIN_PIN 1234 
#define MAX_ATTEMPTS 3 
#define LOCKOUT_TIME 30
#define MIN_YEAR 2000  
#define MAX_YEAR 2099 

u32 ReadNumber(u32 max_digits);
u32 IsLeapYear(u32 year);	   
u32 GetDaysInMonth(u32 month, u32 year);  
void DisplayRTC(void);					  
void ConfigurationMenu(void);			  
void NumberMenu(void);					  
void TimeMenu(void);					  
void DayMenu(void);						  
void DateMenu(void);					  
void ChangeHour(void);					  
void ChangeMinute(void);				  
void ChangeSecond(void);				  
void ChangeDay(void);					  
void ChangeDate(void);					  
void ChangeMonth(void);									  
void ChangeYear(void); 
u32 CheckPIN(void);	
