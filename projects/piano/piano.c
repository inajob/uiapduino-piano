#include "ch32fun.h"
#include <stdio.h>
#include <stdlib.h>
#define TIM2_DEFAULT 0xff
#define SYSTICK_SR_CNTIF (1<<0)
#define SYSTICK_CTLR_STE (1<<0)
#define SYSTICK_CTLR_STIE (1<<1)
#define SYSTICK_CTLR_STCLK (1<<2)
#define SYSTICK_CTLR_STRE (1<<3)
#define SYSTICK_CTLR_SWIE (1<<31)

volatile uint32_t systick_cnt;
volatile uint32_t add = 0;
volatile uint32_t osc = 0; // 0 -> 255*8
volatile uint32_t delta = 0;
volatile uint32_t osc2 = 0; // 0 -> 255*8
volatile uint32_t delta2 = 0;
volatile uint32_t osc3 = 0; // 0 -> 255*8
volatile uint32_t delta3 = 0;
uint32_t tones[] = {81, 92, 97, 109, 122, 130, 146};
/*
 * SysTick割り込みの初期化
 */
void systick_init(void)
{
  /* SysTickの初期化 */
  SysTick->CTLR = 0; // まずは制御レジスタをクリアして停止させる
  
  /* 割り込みコントローラ(NVIC)でSysTick割り込みを有効化 */
  NVIC_EnableIRQ(SysTick_IRQn);
  
  /* 比較レジスタ(CMP)に値を設定（システムクロック/1000 = 1ms間隔） */
  SysTick->CMP = (FUNCONF_SYSTEM_CORE_CLOCK/1000)-1;
  
  /* カウンタを0にリセット */
  SysTick->CNT = 0;
  systick_cnt = 0;
  
  /* 制御レジスタ(CTLR)の設定
     STE: カウンタ有効, STIE: 割り込み有効, STCLK: HCLK(48MHz)を使用 */
  SysTick->CTLR = SYSTICK_CTLR_STE | SYSTICK_CTLR_STIE |
          SYSTICK_CTLR_STCLK;
}
/*
 * SysTick割り込みハンドラ
 * note - __attribute__((interrupt)) は必須！
 */
void SysTick_Handler(void) __attribute__((interrupt));
void SysTick_Handler(void)
{
  /* 比較値を更新して次の割り込みタイミングを設定 (11kHz相当) */
  SysTick->CMP += (FUNCONF_SYSTEM_CORE_CLOCK/(11000));

  /* 割り込みフラグをクリア */
  SysTick->SR = 0;

  /* 内部カウンタと各オシレータの位相を更新 */
  systick_cnt+=add;
  osc += delta;
  osc2 += delta2;
  osc3 += delta3;

  /* 合成した波形（矩形波の和）をTIM1 CH3 (PC3) の比較レジスタに書き込む */
  TIM1->CH3CVR = ((((osc>>3&255))<128?0:255) + (((osc2>>3&255))<128?0:255) + (((osc3>>3)&255)<128?0:255)) >> 1;
}

/*
 * TIM1をPWM出力(PC3)用に初期化
 */
void t1pwm_init( void )
{
  /* RCC (Reset and Clock Control) 設定: GPIOCとTIM1にクロックを供給 */
  RCC->APB2PCENR |= RCC_APB2Periph_GPIOC | RCC_APB2Periph_TIM1;

  /* GPIO設定: PC3ピンを「10MHz出力・多重機能・プッシュプル」に設定
     CFGLRの各ピン4ビットのうち、下位2bitがMode(速度), 上位2bitがCNF(機能) */
  GPIOC->CFGLR &= ~(0xf<<(4*3)); // PC3のビットを一度クリア
  GPIOC->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF)<<(4*3);

  /* TIM1をリセットして初期状態に戻す */
  RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
  RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;
  
  /* プリスケーラ(PSC): 0に設定して分周なし（48MHzでカウント） */
  TIM1->PSC = 0x0000;
  /* オートリロードレジスタ(ATRLR): カウントの最大値。255で1周期（8bit解像度） */
  TIM1->ATRLR = 255;
  
  /* 出力比較モードレジスタ(CHCTLR2):
     OC3M = 110 (PWMモード1: カウントが比較値より小さければHigh)
     OC3PE = 1 (プリロード有効: 設定変更を次の周期から反映) */
  TIM1->CHCTLR2 |= TIM_OC3M_2 | TIM_OC3M_1 | TIM_OC3PE;

  /* キャプチャ/比較有効レジスタ(CCER): チャンネル3の出力をピンへ接続 */
  TIM1->CCER |= TIM_CC3E;

  /* ブレーキ・デッドタイムレジスタ(BDTR): 
     MOE (Main Output Enable): TIM1のみ必要な、全体の出力を許可するビット */
  TIM1->BDTR |= TIM_MOE;

  /* 制御レジスタ1(CTLR1): CEN (Counter Enable) ビットを立ててカウント開始 */
  TIM1->CTLR1 |= TIM_CEN;
}

// function prototype (declaration), definition in "ch32v003fun.c"
int mini_snprintf(char* buffer, unsigned int buffer_len, const char *fmt, ...);

int main()
{
  // 48MHz internal clock
  SystemInit();

  systick_init();
  t1pwm_init();

  Delay_Ms( 100 );
  printf("\r\r\n\npiano example (TIM1 PC3)\n\r");


  // Setup GPIO
  funGpioInitAll();

        if (FLASH->STATR & (1<<14)) NVIC_SystemReset();
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
        FLASH->BOOT_MODEKEYR = FLASH_KEY1;
        FLASH->BOOT_MODEKEYR = FLASH_KEY2;
        FLASH->STATR |= (1<<14);
        FLASH->CTLR = CR_LOCK_Set;
        funPinMode( PD4, GPIO_CFGLR_OUT_10Mhz_PP );

  funPinMode(PC1, GPIO_CNF_IN_PUPD); funDigitalWrite(PC1, 1);
  funPinMode(PC2, GPIO_CNF_IN_PUPD); funDigitalWrite(PC2, 1);
  funPinMode(PD0, GPIO_CNF_IN_PUPD); funDigitalWrite(PD0, 1);
  funPinMode(PC6, GPIO_CNF_IN_PUPD); funDigitalWrite(PC6, 1);
  funPinMode(PC7, GPIO_CNF_IN_PUPD); funDigitalWrite(PC7, 1);
  funPinMode(PC5, GPIO_CNF_IN_PUPD); funDigitalWrite(PC5, 1);
  funPinMode(PA2, GPIO_CNF_IN_PUPD); funDigitalWrite(PA2, 1);
  funPinMode(PA1, GPIO_CNF_IN_PUPD); funDigitalWrite(PA1, 1);

  while(1)
  {
    uint32_t active_tones[3] = {0, 0, 0};
    int tone_idx = 0;

    // Check buttons and fill active_tones (up to 3 voices)
    if (!funDigitalRead(PD0)) if(tone_idx < 3) active_tones[tone_idx++] = tones[2]; // Do 
    if (!funDigitalRead(PC6)) if(tone_idx < 3) active_tones[tone_idx++] = tones[3]; // Re
    if (!funDigitalRead(PC7)) if(tone_idx < 3) active_tones[tone_idx++] = tones[4]; // Mi
    if (!funDigitalRead(PC5)) if(tone_idx < 3) active_tones[tone_idx++] = tones[5]; // Fa
    if (!funDigitalRead(PA2)) if(tone_idx < 3) active_tones[tone_idx++] = tones[6]; // So
    if (!funDigitalRead(PA1)) if(tone_idx < 3) active_tones[tone_idx++] = tones[0] << 1; // High Ra
    if (!funDigitalRead(PC1)) if(tone_idx < 3) active_tones[tone_idx++] = tones[1] << 1; // Si
    if (!funDigitalRead(PC2)) if(tone_idx < 3) active_tones[tone_idx++] = tones[2] << 1; // Do

    delta  = active_tones[0];
    delta2 = active_tones[1];
    delta3 = active_tones[2];

    Delay_Ms(10);
  }
}
