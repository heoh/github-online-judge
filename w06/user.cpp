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

//=============================================================================

static int germs_similarity[MAX_GERM];
static int germs_matched[MAX_GERM];

void gpu_clear() {
	for (int i = 0; i < MAX_CORE; i++) gGpuBufferIndex[i] = 0;
}

void gpu_read() {
	gpu_process(gGpuBuffer);

	for (int coreIndex = 0; coreIndex < MAX_CORE; coreIndex++) {
		for (int bufferIndex = 0; bufferIndex < gGpuBufferIndex[coreIndex]; ) {
			int op = gGpuBuffer[coreIndex][bufferIndex++];
			if (op == 0) {  // info
				int id = gGpuBuffer[coreIndex][bufferIndex++];
				germs[id].size = gGpuBuffer[coreIndex][bufferIndex++];
				germs[id].degree = gGpuBuffer[coreIndex][bufferIndex++];
				germs[id].color = gGpuBuffer[coreIndex][bufferIndex++];
			}
			else if (op == 1) {  // match
				int id = gGpuBuffer[coreIndex][bufferIndex++];
				germs_similarity[id] = gGpuBuffer[coreIndex][bufferIndex++];
			}
		}
	}
}

void init() {
	target.size = -1;
	target.color = -1;
	target.direction = 0;
	target.degree = 0;
	target.shape = -1;

	for (int id = 0; id < MAX_GERM; id++) {
		germs[id].size = -1;
		germs[id].color = -1;
		germs[id].direction = -1;
		germs[id].degree = 0;
		germs[id].shape = -1;
		germs_similarity[id] = -1;
		germs_matched[id] = -1;
	}
}

void info_all() {
	gpu_clear();

	int coreIndex = 0;
	for (int id = 0; id < MAX_GERM; id++) {
		info(coreIndex, id);
		gGpuBufferIndex[coreIndex] += 5;
		coreIndex = (coreIndex + 1) % MAX_CORE;
	}

	gpu_read();
}

bool find_target(int offset) {
	int sizeId = 0;
	for (int id = MAX_GERM - 1; id >= 0; id--) {
		if (germs[id].size == 0) {
			sizeId = id;
			break;
		}
	}

	int sizeCoreIndex = MAX_CORE - 1;
	match(sizeCoreIndex, sizeId);		// size_x0
	scale(sizeCoreIndex, sizeId, 9);
	germs[sizeId].size = germs[sizeId].size + 9;
	match(sizeCoreIndex, sizeId);		// size_x1

	for (int i = 0; i < sizeCoreIndex; i++) {
		int coreIndex = i;
		int id = offset + i;
		match(coreIndex, id);			// direction_x0
		rotate(coreIndex, id, 180);
		germs[id].degree = (germs[id].degree + 180) % 360;
		match(coreIndex, id);			// direction_x1
	}

	gpu_process(gGpuBuffer);

	int size_x0 = gGpuBuffer[sizeCoreIndex][2];
	int size_x1 = gGpuBuffer[sizeCoreIndex][3 + 2];
	int size_dx = size_x1 - size_x0;
	target.size = (9 - size_dx) / 2;

	bool found = false;
	for (int i = 0; i < sizeCoreIndex; i++) {
		int coreIndex = i;
		int id = offset + i;
		int direction_x0 = gGpuBuffer[coreIndex][2];
		int direction_x1 = gGpuBuffer[coreIndex][3 + 2];
		int direction_dx = direction_x1 - direction_x0;
		int direction_error = (180 - direction_dx) / 2;
		germs[id].direction = direction_error;

		int actualSimilarity = gGpuBuffer[coreIndex][3 + 2];

		int similarity = 0;
		// similarity += ABS(target.shape - germs[id].shape);
		similarity += ABS(target.size - germs[id].size);
		int direction = ABS(target.direction - (germs[id].direction + germs[id].degree)) % 360;
		similarity += (direction < 180) ? direction : 360 - direction;

		if (actualSimilarity == similarity) {
			target.color = germs[id].color;
			germs_matched[id] = 1;
			found = true;
		}
		else {
			germs_matched[id] = 0;
		}
	}

	return found;
}

void match_remainings() {
	static int prev_similarity[MAX_GERM];
	int coreIndex = 0;

	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] != -1) continue;
		if (germs[id].color != target.color)
			germs_matched[id] = 0;
	}

	gpu_clear();

	coreIndex = 0;
	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] != -1) continue;

		match(coreIndex, id);	// direction_x0
		gGpuBufferIndex[coreIndex] += 3;
		coreIndex = (coreIndex + 1) % MAX_CORE;
	}

	gpu_read();

	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] != -1) continue;

		prev_similarity[id] = germs_similarity[id];	// direction_x0

		int actualSimilarity = germs_similarity[id];
		int similarity = 0;
		similarity += ABS(target.size - germs[id].size);
		similarity += 180;  // max direction_error

		if (actualSimilarity > similarity)
			germs_matched[id] = 0;
	}

	gpu_clear();

	coreIndex = 0;
	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] != -1) continue;

		rotate(coreIndex, id, 180);
		germs[id].degree = (germs[id].degree + 180) % 360;
		match(coreIndex, id);	// direction_x1
		gGpuBufferIndex[coreIndex] += 3;
		coreIndex = (coreIndex + 1) % MAX_CORE;
	}

	gpu_read();

	coreIndex = 0;
	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] != -1) continue;

		int direction_x0 = prev_similarity[id];
		int direction_x1 = germs_similarity[id];

		int direction_dx = direction_x1 - direction_x0;
		int direction_error = (180 - direction_dx) / 2;
		germs[id].direction = direction_error;

		int actualSimilarity = germs_similarity[id];
		int similarity = 0;
		// similarity += ABS(target.shape - germs[id].shape);
		similarity += ABS(target.size - germs[id].size);
		int direction = ABS(target.direction - (germs[id].direction + germs[id].degree)) % 360;
		similarity += (direction < 180) ? direction : 360 - direction;

		germs_matched[id] = (actualSimilarity == similarity);

		coreIndex = (coreIndex + 1) % MAX_CORE;
	}
}

void submit_answer() {
	int count = 0;
	for (int id = 0; id < MAX_GERM; id++) {
		if (germs_matched[id] == 1) count++;
	}
	result(count);
}

void process() {
	init();
	info_all();
	for (int offset = 0; offset < MAX_GERM; offset += MAX_CORE) {
		bool success = find_target(offset);
		if (success)
			break;
	}
	match_remainings();
	submit_answer();
}
