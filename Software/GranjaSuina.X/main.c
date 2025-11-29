/*
 * File:   main.c
 * Author: Emanuela e Luan
 *
 * Created on 28 de Novembro de 2025, 22:54
 */

#include <xc.h>          //***inclus?o da biblioteca do compilador
#include <pic16f877a.h>  //***inclus?o da biblioteca do chip espec?fico
#include <stdio.h>       //***inclus?o da biblioteca standard padr?o "C"

#pragma config FOSC = HS        // Oscillator Selection bits (HS oscillator)
#pragma config WDTE = ON       // Watchdog Timer Enable bit (WDT disabled)
#pragma config PWRTE = ON       // Power-up Timer Enable bit (PWRT enabled)
#pragma config BOREN = ON      // Brown-out Reset Enable bit (BOR disabled)
#pragma config LVP = OFF        // Low-Voltage (Single-Supply) In-Circuit Serial Programming Enable bit (RB3 is digital I/O, HV on MCLR must be used for programming)
#pragma config CPD = OFF        // Data EEPROM Memory Code Protection bit (Data EEPROM code protection off)
#pragma config WRT = OFF        // Flash Program Memory Write Enable bits (Write protection off; all program memory may be written to by EECON control)
#pragma config CP = OFF         // Flash Program Memory Code Protection bit (Code protection off)
//CLRWDT() --> apenas em loops grandes

#define _XTAL_FREQ 4000000 //***Defini a frequencia do clock, 4Mhz neste caso

//atribuicoes entrada
#define gases PORTAbits.RA0
#define peso PORTAbits.RA1
#define ventoEsq PORTAbits.RA2
#define ventoDir PORTAbits.RA3

#define umid_temp PORTAbits.RB1


//atribuicoes de saída
#define abreCortinaEsq PORTDbits.RD0
#define fechaCortinaEsq PORTDbits.RD1
#define abreCortinaDir PORTDbits.RD2
#define fechaCortinaDir PORTDbits.RD3
#define motorAlim PORTDbits.RD4
#define motorExaust PORTDbits.RD5
#define alertaComida PORTDbits.RD6



void main(void) {
    
    OPTION_REG = 0b11111111; //ativa resistores pull-up
    TRISD = 0b00000000;
    TRISA = 0b11111111;
    TRISB = 0b01000000;
    
    ADCON0 = 0b01000001;
    ADCON1 = 0b10000000;
    
    INTCONbits.GIE = 1;  // interrupcao global
    INTCONbits.INTE = 1; // interrupcao externa rb0
    INTCONbits.T0IE = 1; // interrupcao timer 0
    OPTION_REGbits.INTEDG = 0; //interrupcao borda descida
            
            
    
    //loop principal
    while(1)
    {
        PORTDbits.RD0 = 1;
        PORTDbits.RD1 = 0;
        PORTDbits.RD2 = 1;
        PORTDbits.RD3 = 0;
        PORTDbits.RD4 = 1;
        PORTDbits.RD5 = 1;
        PORTDbits.RD6 = 0; //lampada com logica invertidda
        
        CLRWDT(); 
    };

    
  

    return;
}
