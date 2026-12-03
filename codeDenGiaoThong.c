/*
 * File:   codeDenGiaoThong.c
 * Author: tgphuc
 *
 * Created on Ngày 12 tháng 10 n?m 2026, 17:21
 */

// PIC16F877A Configuration Bit Settings

// 'C' source line config statements

// CONFIG
#pragma config FOSC = XT        // Oscillator Selection bits (XT oscillator)
#pragma config WDTE = OFF       // Watchdog Timer Enable bit (WDT disabled)
#pragma config PWRTE = ON       // Power-up Timer Enable bit (PWRT enabled)
#pragma config BOREN = ON       // Brown-out Reset Enable bit (BOR enabled)
#pragma config LVP = OFF        // Low-Voltage (Single-Supply) In-Circuit Serial Programming Enable bit (RB3 is digital I/O, HV on MCLR must be used for programming)
#pragma config CPD = OFF        // Data EEPROM Memory Code Protection bit (Data EEPROM code protection off)
#pragma config WRT = OFF        // Flash Program Memory Write Enable bits (Write protection off; all program memory may be written to by EECON control)
#pragma config CP = OFF         // Flash Program Memory Code Protection bit (Code protection off)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
#define _XTAL_FREQ 4000000      

const unsigned char ma7seg[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

int dem = 17;         
int trang_thai_pha = 0;   
int time_NS, time_ET; 
int thoi_gian_xanh = 17; 

// Bien trang thai tong thong nhat cho toan bo mach:
// 0: TAT (Power Off)
// 1: BINH THUONG (Auto 17s/20s)
// 2: CAO DIEM (Auto 37s/40s)
// 3: BAN DEM (Nhay vang)
unsigned char chedo_hien_tai = 0; 

// Ham quet hien thi 4 Digit
void Hien_Thi_Tat_Ca(unsigned char chuc_NS, unsigned char dv_NS, unsigned char chuc_ET, unsigned char dv_ET) {
    PORTC = 0x01; PORTD = ma7seg[chuc_NS]; __delay_ms(2);
    PORTC = 0x00; PORTD = 0x00;

    PORTC = 0x02; PORTD = ma7seg[dv_NS]; __delay_ms(2);
    PORTC = 0x00; PORTD = 0x00;

    PORTC = 0x04; PORTD = ma7seg[chuc_ET]; __delay_ms(2);
    PORTC = 0x00; PORTD = 0x00;

    PORTC = 0x08; PORTD = ma7seg[dv_ET]; __delay_ms(2);
    PORTC = 0x00; PORTD = 0x00;
}

// Ham doc tat ca cac nut nhan tich hop quet lien tuc (moi 8ms)
void Quet_Tat_Ca_Nut_Nhan(void) {
    // 1. NUT MODE (RC4): Bat / Tat nguon he thong
    if (PORTCbits.RC4 == 0) {
        __delay_ms(15);
        if (PORTCbits.RC4 == 0) {
            while(PORTCbits.RC4 == 0); // Cho nha phim
            if (chedo_hien_tai == 0) {
                chedo_hien_tai = 1; // Dang tat -> Bat che do Binh thuong
                dem = 17;
                trang_thai_pha = 0;
            } else {
                chedo_hien_tai = 0; // Dang chay bat ky -> Tat mach
            }
        }
    }

    // Neu he thong dang tat thi khong cho bam cac nut khac
    if (chedo_hien_tai == 0) return;

    // 2. NUT CAODIEM (RC5): Chuyen sang Cao diem
    if (PORTCbits.RC5 == 0) {
        __delay_ms(15);
        if (PORTCbits.RC5 == 0) {
            while(PORTCbits.RC5 == 0);
            chedo_hien_tai = 2; // Chuyen sang Cao diem ngay lap tuc
            thoi_gian_xanh = 37;
            if (trang_thai_pha == 0 || trang_thai_pha == 2) {
                if (dem < 37) dem = 37;
            }
        }
    }

    // 3. NUT BANDEM (RC6): Chuyen sang Ban dem
    if (PORTCbits.RC6 == 0) {
        __delay_ms(15);
        if (PORTCbits.RC6 == 0) {
            while(PORTCbits.RC6 == 0);
            chedo_hien_tai = 3; // Chuyen sang Ban dem ngay lap tuc
        }
    }
}

// Ham cho 1 giay chuan xac co long quet nut va quet LED
void Doi_1_Giay(unsigned char c_NS, unsigned char d_NS, unsigned char c_ET, unsigned char d_ET) {
    for (int i = 0; i < 125; i++) {
        Quet_Tat_Ca_Nut_Nhan();
        
        // Neu trang thai thay doi giua chung (vi du dang dem ma bam Mode/CaoDiem/BanDem), thoat ngay
        if (chedo_hien_tai != 1 && chedo_hien_tai != 2) return; 

        Hien_Thi_Tat_Ca(c_NS, d_NS, c_ET, d_ET);
    }
}

void main(void) {
    TRISB = 0x00; 
    TRISD = 0x00; 
    TRISC = 0xF0; // RC4, RC5, RC6 la Input, RC0-RC3 la Output
    
    PORTB = 0xFF; 
    PORTC = 0x00; 

    while(1) {
        // Luon luon tham do nut nhan o dau vong lap chinh
        Quet_Tat_Ca_Nut_Nhan();

        switch(chedo_hien_tai) {
            case 0: // --- TRANG THAI TAT ---
                PORTB = 0xFF; 
                PORTC = 0x00; 
                PORTD = 0x00; // Tat hoan toan LED 7 doan va den don
                break;

            case 1: // --- TRANG THAI BINH THUONG (Xanh 17s) ---
            case 2: // --- TRANG THAI CAO DIEM (Xanh 37s) ---
                if (chedo_hien_tai == 1) thoi_gian_xanh = 17;
                else if (chedo_hien_tai == 2) thoi_gian_xanh = 37;

                // Quan ly pha den giao thong
                switch(trang_thai_pha) {
                    case 0: 
                        PORTB = 0xF3;       // Bac-Nam Xanh, Dong-Tay Do
                        time_NS = dem;      
                        time_ET = dem + 3;  
                        break;
                    case 1: 
                        PORTB = 0xF5;       // Bac-Nam Vang, Dong-Tay Do
                        time_NS = dem;      
                        time_ET = dem;      
                        break;
                    case 2: 
                        PORTB = 0xDE;       // Bac-Nam Do, Dong-Tay Xanh
                        time_NS = dem + 3;  
                        time_ET = dem;      
                        break;
                    case 3: 
                        PORTB = 0xEE;       // Bac-Nam Do, Dong-Tay Vang
                        time_NS = dem;      
                        time_ET = dem;      
                        break;
                }

                // Cho 1 giay chuan xac
                Doi_1_Giay(time_NS / 10, time_NS % 10, time_ET / 10, time_ET % 10);

                // Neu trong luc cho bi chuyen sang Ban dem hoac Tat may thi quay lai dau vong lap while(1) ngay
                if (chedo_hien_tai != 1 && chedo_hien_tai != 2) break;

                dem--;
                if (dem <= 0) {
                    trang_thai_pha++;
                    if (trang_thai_pha == 1 || trang_thai_pha == 3) {
                        dem = 3;  // Vang co dinh 3 giay
                    } 
                    else if (trang_thai_pha == 2) {
                        dem = thoi_gian_xanh; 
                    } 
                    else if (trang_thai_pha > 3) {
                        trang_thai_pha = 0; 
                        dem = thoi_gian_xanh; 
                    }
                }
                break;

            case 3: // --- TRANG THAI BAN DEM (Nhay vang, tat LED 7 doan) ---
                PORTB = 0xED; // Chi nhay vang 2 truc
                PORTC = 0x00; 
                PORTD = 0x00; // Tat LED 7 doan
                
                // Tri hoan nhay vang co long quet nut de phan hoi cuc nhay chuyen qua Mode hoac CaoDiem
                for (int j = 0; j < 50; j++) {
                    Quet_Tat_Ca_Nut_Nhan();
                    if (chedo_hien_tai != 3) break;
                    __delay_ms(10);
                }
                if (chedo_hien_tai != 3) break;

                PORTB = 0xFF; // Tat vang
                PORTC = 0x00; 
                PORTD = 0x00;

                for (int j = 0; j < 50; j++) {
                    Quet_Tat_Ca_Nut_Nhan();
                    if (chedo_hien_tai != 3) break;
                    __delay_ms(10);
                }
                break;
        }
    }
}