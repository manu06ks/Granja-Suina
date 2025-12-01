/* * Biblioteca: dht_granja.h
 * Criado para o Projeto Granja Suína
 * Descrição: Leitura simplificada do DHT22 para PIC16F877A
 */

#ifndef DHT_GRANJA_H
#define	DHT_GRANJA_H

#include <xc.h>

// --- CORREÇÃO DO ERRO PRINCIPAL ---
// A biblioteca precisa saber a frequência para calcular os delays
#ifndef _XTAL_FREQ
#define _XTAL_FREQ 4000000
#endif

// --- CONFIGURAÇÃO DO PINO ---
#define DHT_PINO  PORTBbits.RB1
#define DHT_DIR   TRISBbits.TRISB1

// --- VARIÁVEIS GLOBAIS DA BIBLIOTECA ---
unsigned char dht_temperatura = 0; 
unsigned char dht_umidade = 0;     

// --- FUNÇÕES INTERNAS ---

void DHT_Start_Signal(void) {
    DHT_DIR = 0;   // Saída
    DHT_PINO = 0;  // 0V
    __delay_ms(18); 
    DHT_PINO = 1;  // 5V
    __delay_us(30);
    DHT_DIR = 1;   // Entrada
}

unsigned char DHT_Check_Response(void) {
    __delay_us(40);
    if (DHT_PINO == 0) {
        __delay_us(80);
        if (DHT_PINO == 1) {
            __delay_us(40);
            return 1; 
        }
    }
    return 0; 
}

unsigned char DHT_Read_Byte(void) {
    unsigned char i, resultado = 0;
    for (i = 0; i < 8; i++) {
        while(DHT_PINO == 0); 
        
        __delay_us(30); 
        
        if (DHT_PINO == 1) {
            // Cast explícito para corrigir warning 'implicit conversion'
            resultado = (unsigned char)((resultado << 1) | 1); 
            while(DHT_PINO == 1); 
        } else {
            // Cast explícito para corrigir warning 'implicit conversion'
            resultado = (unsigned char)(resultado << 1); 
        }
    }
    return resultado;
}

// --- FUNÇÃO PRINCIPAL ---
void DHT_Ler_Dados(void) {
    unsigned char check;
    unsigned char rh_int, rh_dec, temp_int, temp_dec, checksum;
    unsigned int temp_completa;

    DHT_Start_Signal();
    check = DHT_Check_Response();
    
    if (check == 1) {
        rh_int = DHT_Read_Byte();      
        rh_dec = DHT_Read_Byte();      
        temp_int = DHT_Read_Byte();    
        temp_dec = DHT_Read_Byte();    
        checksum = DHT_Read_Byte();    
        
        if (checksum == ((rh_int + rh_dec + temp_int + temp_dec) & 0xFF)) {
            
            // Cast para unsigned int para corrigir warning
            temp_completa = (unsigned int)((temp_int << 8) | temp_dec);
            
            if (temp_completa & 0x8000) temp_completa &= 0x7FFF; 

            dht_temperatura = (unsigned char)(temp_completa / 10); 
            dht_umidade = rh_int;
        }
    }
}

#endif	/* DHT_GRANJA_H */