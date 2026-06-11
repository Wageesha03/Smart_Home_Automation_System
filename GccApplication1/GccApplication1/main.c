#define F_CPU 8000000UL // 8MHz ??????? ?????? ??
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>

// LCD 4-bit Mode ???? ???????? (PORTB)
#define LCD_DATA_PORT PORTB
#define LCD_CTRL_PORT PORTB
#define RS PB0
#define EN PB1

// LCD ???? ?????? ?? ?????? (Functions)
void LCD_Command(unsigned char cmd) {
	LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | (cmd & 0xF0);
	LCD_CTRL_PORT &= ~(1<<RS);
	LCD_CTRL_PORT |= (1<<EN);
	_delay_us(1);
	LCD_CTRL_PORT &= ~(1<<EN);
	_delay_us(200);
	LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | (cmd << 4);
	LCD_CTRL_PORT |= (1<<EN);
	_delay_us(1);
	LCD_CTRL_PORT &= ~(1<<EN);
	_delay_ms(2);
}

void LCD_Char(unsigned char data) {
	LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | (data & 0xF0);
	LCD_CTRL_PORT |= (1<<RS);
	LCD_CTRL_PORT |= (1<<EN);
	_delay_us(1);
	LCD_CTRL_PORT &= ~(1<<EN);
	_delay_us(200);
	LCD_DATA_PORT = (LCD_DATA_PORT & 0x0F) | (data << 4);
	LCD_CTRL_PORT |= (1<<EN);
	_delay_us(1);
	LCD_CTRL_PORT &= ~(1<<EN);
	_delay_ms(2);
}

void LCD_Init(void) {
	DDRB = 0xFF; // PORTB ?????? Output
	_delay_ms(20);
	LCD_Command(0x02); // 4-bit mode ??????? ?????
	LCD_Command(0x28); // 2 lines, 5x7 matrix
	LCD_Command(0x0C); // Display ON, Cursor OFF
	LCD_Command(0x01); // Clear display
	_delay_ms(2);
}

void LCD_String(char *str) {
	while(*str) LCD_Char(*str++);
}

void LCD_SetCursor(char row, char pos) {
	if (row == 1) LCD_Command((pos & 0x0F) | 0x80);
	else if (row == 2) LCD_Command((pos & 0x0F) | 0xC0);
}

// ADC (Analog to Digital Converter) ????? ?????
void ADC_Init(void) {
	DDRA = 0x00; // PORTA Input (Sensors)
	ADCSRA = (1<<ADEN) | (1<<ADPS2) | (1<<ADPS1); // ADC Enable, Prescaler 64
}

// ??????? ????? ??????? ???????
uint16_t ADC_Read(uint8_t channel) {
	ADMUX = (1<<REFS0) | (channel & 0x07); 
	ADCSRA |= (1<<ADSC); 
	while(!(ADCSRA & (1<<ADIF))); 
	ADCSRA |= (1<<ADIF); 
	return ADCW;
}

int main(void) {
	DDRC = 0xFF; 
	PORTC = 0x00; 
	
	LCD_Init();
	ADC_Init();
	
	char buffer[20];
	uint16_t temp_raw, ldr_raw, gas_raw, water_raw;
	float temperature;
	int water_percentage;
	
	LCD_String("  SMART HOME  ");
	LCD_SetCursor(2, 0);
	LCD_String("  AUTOMATION  ");
	_delay_ms(2000);
	LCD_Command(0x01); 

	while(1) {
		
		temp_raw = ADC_Read(0);
		temperature = (temp_raw * 4.88) / 10.0;
		
	
		ldr_raw = ADC_Read(1);
		
		
		gas_raw = ADC_Read(2);
		
		
		water_raw = ADC_Read(3);
		water_percentage = (water_raw * 100) / 1023; 
		
		
		LCD_SetCursor(1, 0);
		sprintf(buffer, "T:%dC LDR:%d ", (int)temperature, ldr_raw);
		LCD_String(buffer);
		
		
		
		
		if(temperature > 30) {
			PORTC |= (1<<PC1); // Smart Fan ON
			} else {
			PORTC &= ~(1<<PC1); // Smart Fan OFF
		}
		
		
		if(ldr_raw < 300) {
			PORTC |= (1<<PC0); // Light ON
			} else {
			PORTC &= ~(1<<PC0); // Light OFF
		}
		
		
		LCD_SetCursor(2, 0);
		
		if(gas_raw > 500) { 
			LCD_String("GAS LEAK ALERT! ");
			PORTC |= (1<<PC2); 
			_delay_ms(100);
			PORTC &= ~(1<<PC2); 
		}
		else if (water_percentage < 20) { 
			LCD_String("WATER LOW! PUMP ");
			PORTC |= (1<<PC3); 
		}
		else if (water_percentage > 95) { 
			LCD_String("TANK FULL! OFF  ");
			PORTC &= ~(1<<PC3); 
		}
		else {
			sprintf(buffer, "W-LEVEL: %d%%    ", water_percentage);
			LCD_String(buffer);
		}
		
		_delay_ms(200); 
	}
}