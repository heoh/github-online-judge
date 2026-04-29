static const int MAX_CORE = 16384;
static const int CORE_BUF_SIZE = 1024;

static const int MAX_GERM = 1'000'000;
static const int MAX_COLOR = 16;
static const int MAX_GERM_TYPE = 1000;

static long long SCORE;
static long long gCoreCycle[MAX_CORE];
static int gAnswer;

struct Germs {
	int size;
	int color;
	int direction;
	int degree;
	int shape;
	int usedCore;
};

static struct Germs germs[MAX_GERM], target;

static int gGpuBuffer[MAX_CORE][CORE_BUF_SIZE];
static int gGpuBufferIndex[MAX_CORE];

#define ABS(x) (((x) > 0) ? (x) : -(x))

extern void info(int coreIndex, int id);
extern void rotate(int coreIndex, int id, int degree);
extern void scale(int coreIndex, int id, int scale);
extern void match(int coreIndex, int id);
extern void gpu_process(int sharedBuffer[MAX_CORE][CORE_BUF_SIZE]);
extern void result(int anwer);

void process() {
}
