static const int MAX_CORE = 16384;
static const int MAX_GERM = 1'000'000;
static const int CORE_BUF_SIZE = 1024;

extern void info(int coreIndex, int id);
extern void rotate(int coreIndex, int id, int degree);
extern void scale(int coreIndex, int id, int scale);
extern void match(int coreIndex, int id);
extern void gpu_process(int sharedBuffer[MAX_CORE][CORE_BUF_SIZE]);
extern void result(int anwer);

void process()
{
}
