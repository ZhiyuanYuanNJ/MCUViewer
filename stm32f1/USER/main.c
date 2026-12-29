/*-------------------------------------------------------------------------------
文件名称：main.c
Purpose: Live demo signals for MCUViewer
硬件平台：尼莫M3S开发板
编写整理：shifang
固件库  ：V3.5
技术论坛：www.doflye.net
备    注：通过简单修改可以移植到其他开发板，部分资料来源于网络。
---------------------------------------------------------------------------------*/
#include "led.h"
#include "stm32f10x_dbgmcu.h"
#include "stm32f10x_it.h"

enum
{
	frameRateHz = 100,
	pwmClockHz = 8000,
	pwmSteps = 32,
	framesPerOrbit = 256,
	framesPerScene = 6 * framesPerOrbit,
	sceneCount = 3
};

/* MCUViewer reads these 32-bit globals directly from target RAM. */
volatile float demoX;
volatile float demoY;
volatile float demoLissajousX;
volatile float demoLissajousY;
volatile float demoRoseX;
volatile float demoRoseY;
volatile float demoHeartX;
volatile float demoHeartY;
volatile uint32_t demoScene;
volatile float demoChirp;
volatile float demoBurst;
volatile float demoEnvelope;
volatile uint32_t demoLed2Duty;
volatile uint32_t demoLed3Duty;

static volatile uint32_t demoFrame;
static volatile uint32_t pendingLedDuty;

/* Quarter-wave samples for a 256-step turn. */
static const int16_t sineQuarter[] = {
	0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179,
	7962, 8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732,
	15446, 16151, 16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403,
	22005, 22594, 23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
	27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956, 30273, 30571,
	30852, 31113, 31356, 31580, 31785, 31971, 32137, 32285, 32412, 32521,
	32609, 32678, 32728, 32757, 32767};

static float sine(uint32_t phase)
{
	uint32_t index = phase & 63u;
	int32_t value;

	if ((phase & 64u) != 0u)
		index = 64u - index;
	value = sineQuarter[index];
	if ((phase & 128u) != 0u)
		value = -value;
	return (float)value / 32767.0f;
}

static float pulse(uint32_t position, uint32_t width)
{
	if (position >= width)
		return 0.0f;
	if (position <= width / 2u)
		return (float)(2u * position) / (float)width;
	return (float)(2u * (width - position)) / (float)width;
}

static float heartbeat(uint32_t frame)
{
	uint32_t position = frame % 128u;
	return pulse(position, 20u) + 0.65f * pulse((position + 128u - 24u) % 128u, 14u);
}

static void publishLedDuty(float led2Level, float led3Level)
{
	uint32_t led2 = (uint32_t)(led2Level * pwmSteps + 0.5f);
	uint32_t led3 = (uint32_t)(led3Level * pwmSteps + 0.5f);

	/* Publish both duties together. The ISR latches them at the next PWM boundary. */
	pendingLedDuty = led2 | (led3 << 8);
	demoLed2Duty = (100u * led2 + pwmSteps / 2u) / pwmSteps;
	demoLed3Duty = (100u * led3 + pwmSteps / 2u) / pwmSteps;
}

static void publishFrame(uint32_t frame, uint32_t chirpPhase)
{
	uint32_t phase = frame % framesPerOrbit;
	uint32_t scene = (frame / framesPerScene) % sceneCount;
	float sinTheta = sine(phase);
	float cosTheta = sine(phase + 64u);
	float radius = sine(4u * phase + 64u);
	float lissajousX = sine(3u * phase + 64u);
	float lissajousY = sine(2u * phase);
	float roseX = radius * cosTheta;
	float roseY = radius * sinTheta;
	float heartX = sinTheta * sinTheta * sinTheta;
	float heartY = (13.0f * cosTheta - 5.0f * sine(2u * phase + 64u) - 2.0f * sine(3u * phase + 64u) - radius + 2.5f) / 17.0f;
	float envelope = heartbeat(frame);
	float breathing;

	demoLissajousX = lissajousX;
	demoLissajousY = lissajousY;
	demoRoseX = roseX;
	demoRoseY = roseY;
	demoHeartX = heartX;
	demoHeartY = heartY;
	demoChirp = sine(chirpPhase >> 8);
	demoBurst = envelope * sine((frame % 20u) * 256u / 20u);
	demoEnvelope = envelope;

	switch (scene)
	{
		case 0:
			demoX = lissajousX;
			demoY = lissajousY;
			breathing = 0.5f * (1.0f + sinTheta);
			publishLedDuty(breathing, 1.0f - breathing);
			break;
		case 1:
			demoX = roseX;
			demoY = roseY;
			publishLedDuty(pulse(frame % 64u, 28u), pulse((frame + 32u) % 64u, 28u));
			break;
		default:
			demoX = heartX;
			demoY = heartY;
			publishLedDuty(envelope, heartbeat(frame + 120u));
			break;
	}
	demoScene = scene + 1u;
}

void SysTick_Handler(void)
{
	static uint32_t pwmPhase;
	static uint32_t frameDivider;
	static uint32_t led2Duty;
	static uint32_t led3Duty;
	uint32_t duties;

	if (pwmPhase == 0u)
	{
		duties = pendingLedDuty;
		led2Duty = duties & 0xffu;
		led3Duty = duties >> 8;
		if (led2Duty != 0u)
			LED2_ON;
		if (led3Duty != 0u)
			LED3_ON;
	}
	if (pwmPhase == led2Duty)
		LED2_OFF;
	if (pwmPhase == led3Duty)
		LED3_OFF;
	pwmPhase = (pwmPhase + 1u) % pwmSteps;

	if (++frameDivider == pwmClockHz / frameRateHz)
	{
		frameDivider = 0u;
		++demoFrame;
	}
}

int main(void)
{
	uint32_t lastFrame = 0;
	uint32_t chirpPhase = 0;
	uint32_t frame;
	uint32_t sweep;
	uint32_t ticksPerInterrupt;

	LED_Init();
	LED2_OFF;
	LED3_OFF;
	SystemCoreClockUpdate();
	publishFrame(0u, 0u);

	/* Keep debug enabled in the SysTick setup failure path. */
	DBGMCU_Config(DBGMCU_SLEEP, ENABLE);
	ticksPerInterrupt = SystemCoreClock / pwmClockHz;
	if (ticksPerInterrupt == 0u || SysTick_Config(ticksPerInterrupt) != 0u)
	{
		for (;;)
			__WFI();
	}

	for (;;)
	{
		frame = demoFrame;
		if (frame != lastFrame)
		{
			/* Sweep from 0.5 Hz to 4 Hz and back every eight seconds. */
			sweep = frame % 800u;
			if (sweep > 400u)
				sweep = 800u - sweep;
			chirpPhase = (chirpPhase + (frame - lastFrame) * (328u + 2293u * sweep / 400u)) & 0xffffu;
			lastFrame = frame;
			publishFrame(frame, chirpPhase);
		}
		__NOP(); /* Keep SRAM readable over SWD between frames. */
	}
}
