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


//atribuicoes de saï¿½da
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

// 153 = 60% (Gï¿½s perigoso)
// 100 = Aprox 20ï¿½C (Frio)
// 150 = Aprox 30ï¿½C (Quente)
#define LIMITE_GAS 153      
#define TEMP_FRIO  20
#define TEMP_QUENTE 28
#define VENTO_FORTE 76
#define LIMITE_PESO_BAIXO 51 // ~20% do silo
#define MOTOR PORTDbits.RD4
#define BOTAO PORTBbits.RB0

// Variáveis Globais
volatile unsigned int contador_tempo = 0; // Conta os estouros do Timer
volatile unsigned char motor_ativo = 0;   // Flag de estado do motor

//cabecalho
void Setup(void);
unsigned char Leitura_AD(unsigned char entrada_Ra);
void Controle_Inteligente(void);
void Controle_Silo(void);
void MotorDir_Parar(void);
void MotorEsq_Parar(void);

void __interrupt() isr(void)
{
    // --- Interrupção do Botão (RB0) ---
    if (INTF) // Se a flag de interrupção externa levantou
    {
        if(v_peso > LIMITE_PESO_BAIXO)
        {
            MOTOR = 1;              // Liga o motor
            motor_ativo = 1;        // Marca que o motor está rodando
            contador_tempo = 0;     // Zera o contador de tempo

            // Reinicia e Liga o Timer1
            TMR1H = 0x0B;           // Preload para 100ms (veja cálculo abaixo)
            TMR1L = 0xDC;
            TMR1ON = 1;             // Liga o Timer1
               
        }

            INTF = 0; // Limpa a flag da interrupção externa
    }

    // --- Interrupção do Timer1 (Contagem de Tempo) ---
    if (TMR1IF) // Se a flag do Timer1 levantou (estouro)
    {
        TMR1IF = 0; // Limpa a flag do Timer1
        
        // Recarrega o Timer para contar mais 100ms
        TMR1H = 0x0B;
        TMR1L = 0xDC;

        if (motor_ativo)
        {
            contador_tempo++; // Incrementa a cada 100ms

            // Se passaram 10 segundos (100 x 100ms = 10000ms = 10s)
            if (contador_tempo >= 100)
            {
                MOTOR = 0;       // Desliga o motor
                motor_ativo = 0; // Limpa flag
                TMR1ON = 0;      // Desliga o Timer para economizar processamento
                contador_tempo = 0;
            }
        }
    }
}

void main(void) {
    Setup();  
            
    //leitura dos sensores
    //transforma voltagem (0V a 5V) em um nï¿½mero inteiro (0 a 1023).
    unsigned int timer_dht = 0;
    Lcd_Init();
    
    //loop principal
    while(1) {
        CLRWDT();

        // 1. Leitura Analï¿½gica
        v_gas = Leitura_AD(0);
        v_peso = Leitura_AD(1);
        v_ventoEsq = Leitura_AD(2);
        v_ventoDir = Leitura_AD(3);

        // 2. Leitura DHT (Temporizada)
        timer_dht++;
        if (timer_dht > 10) {
            DHT_Ler_Dados();
            v_temperatura = dht_temperatura;
            v_umidade = dht_umidade;
            timer_dht = 0;
            
            // Debug visual: Se quiser testar sem DHT, descomente abaixo:
            // v_temperatura = 125; 
        }

        // 3. Controles
        Controle_Inteligente();
        
        if(v_peso < LIMITE_PESO_BAIXO)
        {
            alertaComida = 0;
            Lcd_Clear();                    //limpa LCD
            Lcd_Set_Cursor(1,1);
            Lcd_Write_String("SEM COMIDA SUFICIENTE");  //escreve string
            __delay_ms(1000);

            
        }
        else{
            alertaComida = 1;
        }
    
        __delay_ms(10); // Estabilidade do loop
    };
     

    return;
}

void Setup(void)
{  
    TRISA = 0b11111111;
    TRISC = 0b00000000;
    TRISB = 0b00000011; // RB0 e RB1 Entrada (DHT/Int), Resto Saï¿½da (LCD)
    TRISD = 0b00000000; // Tudo Saï¿½da (Motores)
    
    OPTION_REGbits.nRBPU = 0; // Pull-ups ativos (bom para botï¿½es)
    
    OPTION_REGbits.INTEDG = 0; // Interrupção na borda de descida (pressionar)
    INTE = 1;
    
    T1CONbits.T1CKPS1 = 1;
    T1CONbits.T1CKPS0 = 1; 
    T1CONbits.TMR1CS = 0; 
    TMR1IE = 1; // Habilita interrupção do Timer1
    PEIE = 1;   // Habilita interrupções de periféricos

    GIE = 1;
    
    
    // ------------USAR PARA TESTE-------------
    PORTD = 0b11001111;//tudo desligado 
    

    ADCON0 = 0b01000001; 

    // ADCON1: 
    // Bit 7 (ADFM) = 0 -> Justificativa ESQUERDA (Para ler 0-255 no ADRESH)
    // Bits 3-0 (PCFG) = 0000 -> Configura TODOS (AN0 a AN7) como ANALï¿½GICOS
    // Isso garante que RA0, RA1, RA2 e RA3 sejam analï¿½gicos.
    ADCON1 = 0b00000000; 
    
    // Desliga comparadores (importante no 877A)
    CMCON = 0x07;
    
    
    //Interrupï¿½ï¿½es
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

    // conversï¿½o
    ADCON0bits.GO = 1;
    
    // O bit GO fica '1' enquanto converte e vai para '0' quando termina.
    while (ADCON0bits.GO == 1); 
    
    // Retorna o valor do registrador
    return ADRESH; 
}

//abre pra direita
//fecha ora esquerda
//lï¿½gica invertida-->1 desliga, 0 liga
void MotorEsq_Abrir(void)
{ 
    fechaCortinaEsq = 1; // Garante que FECHAR estï¿½ DESLIGADO
    __delay_ms(20);      // Tempo morto para evitar curto
    abreCortinaEsq = 0;  // LIGA o ABRIR (Nï¿½vel Baixo)
}

void MotorEsq_Fechar(void)
{
    abreCortinaEsq = 1;  // Garante que ABRIR estï¿½ DESLIGADO
    __delay_ms(20);      
    fechaCortinaEsq = 0; // LIGA o FECHAR (Nï¿½vel Baixo)
}

void MotorEsq_Parar(void)
{
    abreCortinaEsq = 1;  // Desliga
    __delay_us(50);
    fechaCortinaEsq = 1; // Desliga
}

void MotorDir_Abrir(void)
{ 
    fechaCortinaDir = 1; // Desliga Fecha
    __delay_ms(20);
    abreCortinaDir = 0;  // Liga Abre
}

void MotorDir_Fechar(void)
{
    abreCortinaDir = 1;  // Desliga Abre
    __delay_ms(20);
    fechaCortinaDir = 0; // Liga Fecha
}

void MotorDir_Parar(void)
{
    abreCortinaDir = 1;  // Desliga
    __delay_us(50);
    fechaCortinaDir = 1; // Desliga
}
// --- Lï¿½GICA PRINCIPAL ---
void Controle_Inteligente(void) {
    
    // 1. PRIORIDADE Mï¿½XIMA: Gï¿½S Tï¿½XICO
    if (v_gas > LIMITE_GAS) {
        // PERIGO! Liga exaustor no mï¿½ximo independente da temperatura
        motorExaust = 1; 
        
        // Se estiver FRIO, mantï¿½m cortinas fechadas para nï¿½o congelar os animais
        // O exaustor farï¿½ a troca de ar forï¿½ada.
        if (v_temperatura < TEMP_FRIO) {
            MotorEsq_Fechar();
            MotorDir_Fechar();
        } 
        // Se Nï¿½O estiver frio, abre tudo para ajudar a limpar o gï¿½s rï¿½pido
        else {
            MotorEsq_Abrir();
            MotorDir_Abrir();
        }
        return; // SAI DA FUNï¿½ï¿½O AQUI. Nï¿½o executa o resto (Gï¿½s ï¿½ prioridade).
    }

    // 2. PRIORIDADE Mï¿½DIA: TEMPERATURA
    // Se nï¿½o tem gï¿½s, verificamos o conforto tï¿½rmico
    
    // CENï¿½RIO: CALOR
    if (v_temperatura > TEMP_QUENTE) {
        motorExaust = 1; // Ajuda a tirar calor
        
        // AQUI ENTRA O VENTO (Tï¿½nel de Vento para resfriar)
        if (v_ventoEsq > VENTO_FORTE && v_ventoEsq > (v_ventoDir + 20)) {
            // Vento vem da Esquerda: Fecha Esq (Proteï¿½ï¿½o), Abre Dir (Sucï¿½ï¿½o)
            MotorEsq_Fechar();
            MotorDir_Abrir();
        }
        else if (v_ventoDir > VENTO_FORTE && v_ventoDir > (v_ventoEsq + 20)) {
            // Vento vem da Direita: Fecha Dir (Proteï¿½ï¿½o), Abre Esq (Sucï¿½ï¿½o)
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
    
    // CENï¿½RIO: FRIO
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
    
    // CENï¿½RIO: TEMPERATURA IDEAL (Nem frio, nem calor)
    else {
        motorExaust = 0;
        MotorEsq_Parar(); // Para motores onde estï¿½o
        MotorDir_Parar();
    }
}

