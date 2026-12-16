#include "ccm_test.h"

#define BENCHMARK_ITERATIONS    (100U)
#define WORKLOAD_ROUNDS         (512U)
#define WORKLOAD_STEP_MASK      (0x3FU)

typedef void (*BenchmarkFunction)(void);

static uint32_t BenchmarkHclk;
static volatile uint32_t BenchmarkSink;

/*
 * 64 deliberately separate branch targets create a larger instruction
 * working set.  Each target contains data-dependent branches and a different
 * constant, preventing the compiler/linker from folding them together.
 */
#define WORKLOAD_STEP_LIST(X) \
	X(0)  X(1)  X(2)  X(3)  X(4)  X(5)  X(6)  X(7)  \
	X(8)  X(9)  X(10) X(11) X(12) X(13) X(14) X(15) \
	X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) \
	X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31) \
	X(32) X(33) X(34) X(35) X(36) X(37) X(38) X(39) \
	X(40) X(41) X(42) X(43) X(44) X(45) X(46) X(47) \
	X(48) X(49) X(50) X(51) X(52) X(53) X(54) X(55) \
	X(56) X(57) X(58) X(59) X(60) X(61) X(62) X(63)

#define STEP_BODY(ID) \
	uint32_t shift = ((ID) % 13U) + 3U; \
	uint32_t constant = 0x9E3779B9U ^ (((ID) + 1U) * 0x045D9F3BU); \
	value ^= constant; \
	if((value & (1UL << ((ID) & 15U))) != 0U) \
	{ \
		value = (value << shift) | (value >> (32U - shift)); \
		value += constant ^ (value >> 7); \
	} \
	else \
	{ \
		value = (value >> shift) | (value << (32U - shift)); \
		value ^= constant + (value << 5); \
	} \
	if((value & 0x00010001U) == 0x00010001U) \
	{ \
		value ^= (value >> 11) + 0x7F4A7C15U; \
	} \
	else if((value & 0x80008000U) != 0U) \
	{ \
		value += (value << 9) ^ 0xA5A5A5A5U; \
	} \
	else \
	{ \
		value -= (value >> 3) ^ 0x3C6EF372U; \
	} \
	return value ^ (value >> (((ID) % 5U) + 1U))

/* All CCM workload code is copied from Flash to CCM1 by the scatter loader. */
#pragma arm section code = "CCM1CODE1"

#define DEFINE_CCM_STEP(ID) \
	static uint32_t CCM_Step##ID(uint32_t value) __attribute__((noinline)); \
	static uint32_t CCM_Step##ID(uint32_t value) { STEP_BODY(ID); }
WORKLOAD_STEP_LIST(DEFINE_CCM_STEP)
#undef DEFINE_CCM_STEP

static uint32_t CCM_Dispatch(uint32_t index, uint32_t value) __attribute__((noinline));
static uint32_t CCM_Dispatch(uint32_t index, uint32_t value)
{
	switch(index)
	{
#define CCM_CASE(ID) case ID: return CCM_Step##ID(value);
		WORKLOAD_STEP_LIST(CCM_CASE)
#undef CCM_CASE
		default: return value;
	}
}

static uint32_t CCM_Workload(uint32_t seed) __attribute__((noinline));
static uint32_t CCM_Workload(uint32_t seed)
{
	uint32_t round;
	uint32_t state = seed;
	for(round = 0U; round < WORKLOAD_ROUNDS; round++)
	{
		state = CCM_Dispatch((state ^ (state >> 11) ^ round) & WORKLOAD_STEP_MASK,
			state + (round * 0x9E3779B9U));
	}
	return state;
}

#pragma arm section

/* Flash-resident copy of exactly the same branch and calculation workload. */
#define DEFINE_FLASH_STEP(ID) \
	static uint32_t Flash_Step##ID(uint32_t value) __attribute__((noinline)); \
	static uint32_t Flash_Step##ID(uint32_t value) { STEP_BODY(ID); }
WORKLOAD_STEP_LIST(DEFINE_FLASH_STEP)
#undef DEFINE_FLASH_STEP

static uint32_t Flash_Dispatch(uint32_t index, uint32_t value) __attribute__((noinline));
static uint32_t Flash_Dispatch(uint32_t index, uint32_t value)
{
	switch(index)
	{
#define FLASH_CASE(ID) case ID: return Flash_Step##ID(value);
		WORKLOAD_STEP_LIST(FLASH_CASE)
#undef FLASH_CASE
		default: return value;
	}
}

static uint32_t Flash_Workload(uint32_t seed) __attribute__((noinline));
static uint32_t Flash_Workload(uint32_t seed)
{
	uint32_t round;
	uint32_t state = seed;
	for(round = 0U; round < WORKLOAD_ROUNDS; round++)
	{
		state = Flash_Dispatch((state ^ (state >> 11) ^ round) & WORKLOAD_STEP_MASK,
			state + (round * 0x9E3779B9U));
	}
	return state;
}

void CCM_Funtion1(void) __attribute__((section("CCM1CODE1")));
void CCM_Funtion1(void) { BenchmarkSink = CCM_Workload(0x13579BDFU); }

void CCM_Funtion2(void) __attribute__((section("CCM1CODE2")));
void CCM_Funtion2(void) { BenchmarkSink = CCM_Workload(0x2468ACE0U); }

void CCM_Funtion3(void) __attribute__((section("CCM1CODE3")));
void CCM_Funtion3(void) { BenchmarkSink = CCM_Workload(0x55AA55AAU); }

void CCM_Funtion4(void) __attribute__((section("CCM2CODE1")));
void CCM_Funtion4(void) { BenchmarkSink = CCM_Workload(0xA55AA55AU); }

void CCM_Funtion5(void) __attribute__((section("CCM2CODE2")));
void CCM_Funtion5(void) { BenchmarkSink = CCM_Workload(0x0F1E2D3CU); }

void CCM_Funtion6(void) __attribute__((section("CCM2CODE3")));
void CCM_Funtion6(void) { BenchmarkSink = CCM_Workload(0x89ABCDEFU); }

void Flash_Funtion1(void) { BenchmarkSink = Flash_Workload(0x13579BDFU); }
void Flash_Funtion2(void) { BenchmarkSink = Flash_Workload(0x2468ACE0U); }
void Flash_Funtion3(void) { BenchmarkSink = Flash_Workload(0x55AA55AAU); }
void Flash_Funtion4(void) { BenchmarkSink = Flash_Workload(0xA55AA55AU); }
void Flash_Funtion5(void) { BenchmarkSink = Flash_Workload(0x0F1E2D3CU); }
void Flash_Funtion6(void) { BenchmarkSink = Flash_Workload(0x89ABCDEFU); }

static void DWT_CycleCounterInit(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0U;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static uint32_t MeasureCycles(BenchmarkFunction function)
{
	uint32_t i;
	uint32_t cycles;
	uint32_t primask;

	function();
	primask = __get_PRIMASK();
	__disable_irq();
	__DSB();
	__ISB();
	DWT->CYCCNT = 0U;
	for(i = 0U; i < BENCHMARK_ITERATIONS; i++)
	{
		function();
	}
	__DSB();
	cycles = DWT->CYCCNT;
	if(primask == 0U)
	{
		__enable_irq();
	}
	return cycles;
}

static void PrintBenchmark(uint32_t index,
	BenchmarkFunction ccmFunction, BenchmarkFunction flashFunction)
{
	uint32_t ccmCycles;
	uint32_t flashCycles;
	uint32_t ccmResult;
	uint32_t flashResult;
	uint32_t ratioX100;
	uint32_t ccmAverage;
	uint32_t flashAverage;
	uint32_t ccmTimeNs;
	uint32_t flashTimeNs;

	ccmCycles = MeasureCycles(ccmFunction);
	ccmResult = BenchmarkSink;
	flashCycles = MeasureCycles(flashFunction);
	flashResult = BenchmarkSink;
	ratioX100 = (ccmCycles != 0U) ? ((flashCycles * 100U) / ccmCycles) : 0U;
	ccmAverage = ccmCycles / BENCHMARK_ITERATIONS;
	flashAverage = flashCycles / BENCHMARK_ITERATIONS;
	ccmTimeNs = (uint32_t)(((uint64_t)ccmAverage * 1000000000ULL) / BenchmarkHclk);
	flashTimeNs = (uint32_t)(((uint64_t)flashAverage * 1000000000ULL) / BenchmarkHclk);

	bsp_log_info("Function%u: CCM=0x%p, Flash=0x%p, result=%s (0x%08x)\n",
		index, ccmFunction, flashFunction,
		(ccmResult == flashResult) ? "MATCH" : "MISMATCH", flashResult);
	bsp_log_info("  %u runs: CCM=%u cycles, Flash=%u cycles\n",
		BENCHMARK_ITERATIONS, ccmCycles, flashCycles);
	bsp_log_info("  average: CCM=%u cycles (%u.%03u us), Flash=%u cycles (%u.%03u us)\n",
		ccmAverage, ccmTimeNs / 1000U, ccmTimeNs % 1000U,
		flashAverage, flashTimeNs / 1000U, flashTimeNs % 1000U);
	bsp_log_info("  Flash/CCM=%u.%02ux\n",
		ratioX100 / 100U, ratioX100 % 100U);
}

void CCM_Test(void)
{
	rcc_clocks_t clocks;

	rcc_clocks_get(&clocks);
	BenchmarkHclk = clocks.hclk;
	DWT_CycleCounterInit();
	bsp_log_info("\nCCM versus Flash branch workload\n");
	bsp_log_info("%u branch targets, %u rounds/run, %u measured runs, HCLK=%u Hz\n",
		WORKLOAD_STEP_MASK + 1U, WORKLOAD_ROUNDS,
		BENCHMARK_ITERATIONS, BenchmarkHclk);
	PrintBenchmark(1U, CCM_Funtion1, Flash_Funtion1);
	PrintBenchmark(2U, CCM_Funtion2, Flash_Funtion2);
	PrintBenchmark(3U, CCM_Funtion3, Flash_Funtion3);
	PrintBenchmark(4U, CCM_Funtion4, Flash_Funtion4);
	PrintBenchmark(5U, CCM_Funtion5, Flash_Funtion5);
	PrintBenchmark(6U, CCM_Funtion6, Flash_Funtion6);
}
