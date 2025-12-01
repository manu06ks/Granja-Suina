/*
 * File:   main.c
 * Author: Emanuela e Luan
 *
 * Created on 28 de Novembro de 2025, 22:54
 */

#include <xc.h>          //***inclus?o da biblioteca do compilador
#include <pic16f877a.h>  //***inclus?o da biblioteca do chip espec?fico
#include <stdio.h>       //***inclus?o da biblioteca standard padr?o "C"
#include "dht_granja.h"
#include "lcd.h"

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


//atribuicoes de sa�da
#define abreCortinaEsq PORTDbits.RD0
#define fechaCortinaEsq PORTDbits.RD1
#define abreCortinaDir PORTDbits.RD2
#define fechaCortinaDir PORTDbits.RD3
#define motorAlim PORTDbits.RD4
#define motorExaust PORTDbits.RD5
#define alertaComida PORTDbits.RD6

unsigned char v_gas = 0, v_peso = 0, v_ventoEsq = 0, v_ventoDir = 0;
unsigned char v_temperatura = 24, v_umidade =0; //char guarda um numero de 0 a 255
unsigned int contador_timer = 0;

// 153 = 60% (G�s perigoso)
// 100 = Aprox 20�C (Frio)
// 150 = Aprox 30�C (Quente)
#define LIMITE_GAS 153      
#define TEMP_FRIO  20
#define TEMP_QUENTE 28
#define VENTO_FORTE 76
#define LIMITE_PESO_BAIXO 51 // ~20% do silo

//cabecalho
void Setup(void);
unsigned char Leitura_AD(unsigned char entrada_Ra);
void Controle_Inteligente(void);
void Controle_Silo(void);

void main(void) {
    Setup();  
            
    //leitura dos sensores
    //transforma voltagem (0V a 5V) em um n�mero inteiro (0 a 1023).
    unsigned int timer_dht = 0;
    Lcd_Init();
    
    //loop principal
    while(1) {
        CLRWDT();

        // 1. Leitura Anal�gica
        v_gas = Leitura_AD(0);
        v_peso = Leitura_AD(1);
        v_ventoEsq = Leitura_AD(2);
        v_ventoDir = Leitura_AD(3);

        // 2. Leitura DHT (Temporizada)
        timer_dht++;
        if (timer_dht > 50) {
            DHT_Ler_Dados();
            v_temperatura = dht_temperatura;
            v_umidade = dht_umidade;
            timer_dht = 0;
            
            // Debug visual: Se quiser testar sem DHT, descomente abaixo:
            // v_temperatura = 125; 
        }

        // 3. Controles
        Controle_Inteligente();
        Controle_Silo();
        
        __delay_ms(10); // Estabilidade do loop
    };
     

    return;
}

void Setup(void)
{  
    TRISA = 0b11111111;
    TRISC = 0b00000000;
    TRISB = 0b00000011; // RB0 e RB1 Entrada (DHT/Int), Resto Sa�da (LCD)
    TRISD = 0b00000000; // Tudo Sa�da (Motores)
    
    OPTION_REGbits.nRBPU = 0; // Pull-ups ativos (bom para bot�es)
    
    
    // ------------USAR PARA TESTE-------------
    PORTD = 0b11001111;//tudo desligado 
    

    ADCON0 = 0b01000001; 

    // ADCON1: 
    // Bit 7 (ADFM) = 0 -> Justificativa ESQUERDA (Para ler 0-255 no ADRESH)
    // Bits 3-0 (PCFG) = 0000 -> Configura TODOS (AN0 a AN7) como ANAL�GICOS
    // Isso garante que RA0, RA1, RA2 e RA3 sejam anal�gicos.
    ADCON1 = 0b00000000; 
    
    // Desliga comparadores (importante no 877A)
    CMCON = 0x07;
    
    
    //Interrup��es
    INTCONbits.GIE = 1;  
    INTCONbits.INTE = 1; 
    INTCONbits.T0IE = 1; 
    OPTION_REGbits.INTEDG = 0; 
    
    
/*TESTE
        abreCortinaEsq = 1; //desligado -> logica inv
        fechaCortinaEsq = 0;//ligado
        abreCortinaDir = 1;//desl
        fechaCortinaDir = 0;//ligado
 *       motorAlim = 1; / ligado
        motorExaust = 1;//ligado
        alertaComida = 0; //lampada com logica invertidda
*/
    
  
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

    // convers�o
    ADCON0bits.GO = 1;
    
    // O bit GO fica '1' enquanto converte e vai para '0' quando termina.
    while (ADCON0bits.GO == 1); 
    
    // Retorna o valor do registrador
    return ADRESH; 
}

//abre pra direita
//fecha ora esquerda
//l�gica invertida-->1 desliga, 0 liga
void MotorEsq_Abrir()
{ 
    fechaCortinaEsq = 1; // Garante que FECHAR est� DESLIGADO
    __delay_ms(20);      // Tempo morto para evitar curto
    abreCortinaEsq = 0;  // LIGA o ABRIR (N�vel Baixo)
}

void MotorEsq_Fechar()
{
    abreCortinaEsq = 1;  // Garante que ABRIR est� DESLIGADO
    __delay_ms(20);      
    fechaCortinaEsq = 0; // LIGA o FECHAR (N�vel Baixo)
}

void MotorEsq_Parar()
{
    abreCortinaEsq = 1;  // Desliga
    __delay_us(50);
    fechaCortinaEsq = 1; // Desliga
}

void MotorDir_Abrir()
{ 
    fechaCortinaDir = 1; // Desliga Fecha
    __delay_ms(20);
    abreCortinaDir = 0;  // Liga Abre
}

void MotorDir_Fechar()
{
    abreCortinaDir = 1;  // Desliga Abre
    __delay_ms(20);
    fechaCortinaDir = 0; // Liga Fecha
}

void MotorDir_Parar()
{
    abreCortinaDir = 1;  // Desliga
    __delay_us(50);
    fechaCortinaDir = 1; // Desliga
}
// --- L�GICA PRINCIPAL ---
void Controle_Inteligente(void) {
    
    // 1. PRIORIDADE M�XIMA: G�S T�XICO
    if (v_gas > LIMITE_GAS) {
        // PERIGO! Liga exaustor no m�ximo independente da temperatura
        motorExaust = 1; 
        
        // Se estiver FRIO, mant�m cortinas fechadas para n�o congelar os animais
        // O exaustor far� a troca de ar for�ada.
        if (v_temperatura < TEMP_FRIO) {
            MotorEsq_Fechar();
            MotorDir_Fechar();
        } 
        // Se N�O estiver frio, abre tudo para ajudar a limpar o g�s r�pido
        else {
            MotorEsq_Abrir();
            MotorDir_Abrir();
        }
        return; // SAI DA FUN��O AQUI. N�o executa o resto (G�s � prioridade).
    }

    // 2. PRIORIDADE M�DIA: TEMPERATURA
    // Se n�o tem g�s, verificamos o conforto t�rmico
    
    // CEN�RIO: CALOR
    if (v_temperatura > TEMP_QUENTE) {
        motorExaust = 1; // Ajuda a tirar calor
        
        // AQUI ENTRA O VENTO (T�nel de Vento para resfriar)
        if (v_ventoEsq > VENTO_FORTE && v_ventoEsq > (v_ventoDir + 20)) {
            // Vento vem da Esquerda: Fecha Esq (Prote��o), Abre Dir (Suc��o)
            MotorEsq_Fechar();
            MotorDir_Abrir();
        }
        else if (v_ventoDir > VENTO_FORTE && v_ventoDir > (v_ventoEsq + 20)) {
            // Vento vem da Direita: Fecha Dir (Prote��o), Abre Esq (Suc��o)
            MotorDir_Fechar();
            MotorEsq_Abrir();
        }
        else {
            // Sem vento forte ou vento igual: Abre tudo para ventilar
            MotorEsq_Abrir();
            MotorDir_Abrir();
                Lcd_Clear();                    //limpa LCD
                Lcd_Set_Cursor(1,1);
                Lcd_Write_String("ABRINDO CORTINAS");  //escreve string
                __delay_ms(1000);
    
        }
    }
    
    // CEN�RIO: FRIO
    else if (v_temperatura < TEMP_FRIO) {
        motorExaust = 0; // Desliga ventilador
        // Fecha tudo para manter calor
        MotorEsq_Fechar();
        MotorDir_Fechar();
            Lcd_Clear();                    //limpa LCD
            Lcd_Set_Cursor(1,1);
            Lcd_Write_String("FECHANDO CORTINAS");  //escreve string
            __delay_ms(1000);
    }
    
    // CEN�RIO: TEMPERATURA IDEAL (Nem frio, nem calor)
    else {
        motorExaust = 0;
        MotorEsq_Parar(); // Para motores onde est�o
        MotorDir_Parar();
    }
}
void Controle_Silo(void)
{
    // MotorAlim: L�gica Normal (1=Liga)
    //  L�gica Invertida (0=Liga)
    
    if (v_peso < LIMITE_PESO_BAIXO) {
        motorAlim = 1;    // Liga Motor
        alertaComida = 0; // Liga Alerta (0V)
    } else {
        motorAlim = 0;    // Desliga Motor
        alertaComida = 1; // Desliga Alerta (5V)
    }
}
