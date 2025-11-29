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


unsigned char v_gas = 0, v_peso = 0, v_ventoEsq = 0, v_ventoDir = 0;
unsigned char v_temperatura = 0, v_umidade =0; //char guarda um numero de 0 a 255
unsigned int contador_timer = 0;


//cabecalho
void Setup(void);
unsigned char Leitura_AD(unsigned char entrada_Ra);
void ControleCortinas(void);

void main(void) {
    Setup();  
            
    //leitura dos sensores
    //transforma voltagem (0V a 5V) em um número inteiro (0 a 1023).
 
    
    //loop principal
    while(1)
    {
        
        v_gas = Leitura_AD(0);
        v_peso = Leitura_AD(1);
        v_ventoEsq = Leitura_AD(2);
        v_ventoDir = Leitura_AD(3);
        
        //leitura DHT
        /*if (contador_timer > 500) { // Exemplo de uso do Timer
             Ler_DHT22(); 
             contador_timer = 0;
        }*/
        
        ControleCortinas();


/*TESTE
        abreCortinaEsq = 1;
        fechaCortinaEsq = 0;
        abreCortinaDir = 1;
        fechaCortinaDir = 0;
        motorAlim = 1;
        motorExaust = 1;
        alertaComida = 0; //lampada com logica invertidda
*/
        
        CLRWDT(); 
    };

    
  

    return;
}

void Setup(void)
{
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
    
    //entradas analogicas
    ADCON1bits.PCFG3 = 0;
    ADCON1bits.PCFG2 = 0;
    ADCON1bits.PCFG1 = 1;
    ADCON1bits.PCFG0 = 0;
   
   // Modo 8 bits
    ADCON1bits.ADFM = 0; 
   
   
   // Clock de conversão
   ADCON0bits.ADCS1 = 0; 
   ADCON0bits.ADCS0 = 1; //mais estavel
   
   ADCON0bits.ADON = 1;     
}


unsigned char Leitura_AD(unsigned char entrada_Ra) {
    
    // Zera os bits de canal antes de setar o novo
    ADCON0bits.CHS2 = 0;
    ADCON0bits.CHS1 = 0;
    ADCON0bits.CHS0 = 0;

 
    if (entrada_Ra == 0) { // RA0
        ADCON0bits.CHS0 = 0; ADCON0bits.CHS1 = 0; ADCON0bits.CHS2 = 0;
    }
    else if (entrada_Ra == 1) { // RA1
        ADCON0bits.CHS0 = 1; ADCON0bits.CHS1 = 0; ADCON0bits.CHS2 = 0;
    }
    else if (entrada_Ra == 2) { // RA2
        ADCON0bits.CHS0 = 0; ADCON0bits.CHS1 = 1; ADCON0bits.CHS2 = 0;
    }
    else if (entrada_Ra == 3) { // RA3
        ADCON0bits.CHS0 = 1; ADCON0bits.CHS1 = 1; ADCON0bits.CHS2 = 0;
    }

    // Tempo para carregar o capacitor
    __delay_us(20); 

    // conversão
    ADCON0bits.GO = 1;
    
    // O bit GO fica '1' enquanto converte e vai para '0' quando termina.
    while (ADCON0bits.GO == 1); 
    
    // Retorna o valor do registrador
    return ADRESH; 
}

void ControleCortinas(void)
{
    if(v_ventoEsq > 76 || v_ventoDir > 76)
    {
        if(v_ventoEsq > v_ventoDir)
        {
            fechaCortinaEsq = 1;
            abreCortinaDir = 1;
            __delay_ms(10);
            fechaCortinaEsq = 0;
            abreCortinaDir = 0;
        }
        else{
            abreCortinaEsq = 1;
            fechaCortinaDir = 1;
            __delay_ms(10);
            abreCortinaEsq = 0;
            fechaCortinaDir = 0;

        }
    }
}

