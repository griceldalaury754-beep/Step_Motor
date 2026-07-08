/*
 * ceshi_app.h — 门控应用层头文件
 */

#ifndef APP_CESHI_APP_H_
#define APP_CESHI_APP_H_

#include "bsp_system.h"

void    Door_Open(void);
void    Door_Close(void);
uint8_t Door_IsClosed(void);
void    Door_Task(void);

#endif /* APP_CESHI_APP_H_ */
