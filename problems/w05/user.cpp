#define rep(i,n) for(int i=0;i<(n);++i)
#define rng(i,a,b) for(int i=(a);i<(b);++i)

template<typename T, typename Cmp>
void msort(T* a, int l, int r, Cmp cmp) {
    static T tmp[1'000'000];
    if (r-l<=1) return;
    int m=(l+r)/2, i=l, j=m, k=l;
    msort(a,l,m,cmp); msort(a,m,r,cmp);
    while(i<m&&j<r) tmp[k++]=cmp(a[i],a[j])?a[i++]:a[j++];
    while(i<m) tmp[k++]=a[i++];
    while(j<r) tmp[k++]=a[j++];
    rng(t,l,r) a[t]=tmp[t];
}


#define ABS(x)    ((x) > 0 ? (x) : -(x))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) < (b) ? (b) : (a))

struct Coordinates
{
    int y;
    int x;

    Coordinates()
    {
        y = x = 0;
    }
    Coordinates(int _y, int _x)
    {
        y = _y;
        x = _x;
    }

    int operator-(Coordinates& param)
    {
        return ABS(y - param.y) + ABS(x - param.x);
    }
};

struct Product
{
    int id;
    int count;

    Product()
    {
        id = count = 0;
    }
    Product(int _id, int _count)
    {
        id = _id;
        count = _count;
    }
};

extern int truckMove(int);
extern int truckLoading(int, int[], int);

static int CENTER_NUM;
static int PRODUCT_NUM;
static int DELIVERY_NUM;

static Coordinates center_coordinates_list[1'000];
static Product center_product_list[1'000][100];
static int center_product_size[1'000];

static Coordinates delivery_coordinates_list[1'000'000];
static int delivery_order_list[1'000'000];

static int product_stock_count[10'000];
static Coordinates truck_pos;
static int truck_package_list[50];
static int truck_package_count;


void sendCenterList(int N, int M, Coordinates centerCoordinatesList[], Product centerProductList[][100], int centerProductSize[]) {
    CENTER_NUM = N;
    PRODUCT_NUM = M;

    rep(i, PRODUCT_NUM) product_stock_count[i] = 0;

    rep(i, CENTER_NUM) {
        center_coordinates_list[i] = centerCoordinatesList[i];
        center_product_size[i] = centerProductSize[i];
        rep(j, center_product_size[i]) {
            Product p = center_product_list[i][j] = centerProductList[i][j];
            product_stock_count[p.id] += p.count;
        }
    }
}

void sendDeliveryList(int K, Coordinates deliveryCoordinatesList[], int deliveryProductList[]) {
    DELIVERY_NUM = K;

    rep(i, DELIVERY_NUM) {
        delivery_coordinates_list[i] = deliveryCoordinatesList[i];
        delivery_order_list[i] = deliveryProductList[i];
    }
}


static int product_center_list[10'000][20];
static int product_center_count[10'000];

static int delivery_order_score[1'000'000];
static int delivery_center_assign[1'000'000];
static int delivery_center_dist[1'000'000];
static int center_delivery_assign[1'000][3'000];
static int center_delivery_count[1'000];

void init() {
    rep(i, PRODUCT_NUM) {
        product_center_count[i] = 0;
    }

    rep(i, CENTER_NUM) {
        rep(j, center_product_size[i]) {
            Product p = center_product_list[i][j];
            product_center_list[p.id][product_center_count[p.id]++] = i;
        }
    }
}

void calc_score() {
    rep(d, DELIVERY_NUM) {
        Coordinates d_pos = delivery_coordinates_list[d];
        int p = delivery_order_list[d];
        int& d_score = delivery_order_score[d];

        int* pc_list = product_center_list[p];
        int pc_size = product_center_count[p];

        d_score = 0;
        rep(_c, pc_size){int c=pc_list[_c];
            Coordinates c_pos = center_coordinates_list[c];
            int dist = d_pos - c_pos;
            d_score += dist*dist;
        }
    }
}

int cmp_d_score_desc(const int a, const int b) { return -(delivery_order_score[a] - delivery_order_score[b]); }
int cmp_d_cdist_asc(const int a, const int b) { return (delivery_center_dist[a] - delivery_center_dist[b]); }

void assign() {
    rep(i, CENTER_NUM) center_delivery_count[i] = 0;
    rep(i, DELIVERY_NUM) delivery_center_assign[i] = -1;

    static int delivery_list[1'000'000];
    rep(i, DELIVERY_NUM) delivery_list[i] = i;
    msort(delivery_list, 0, DELIVERY_NUM, cmp_d_score_desc);

    rep(_d, DELIVERY_NUM){int d=delivery_list[_d];
        Coordinates d_pos = delivery_coordinates_list[d];
        int p = delivery_order_list[d];
        int* pc_list = product_center_list[p];
        int pc_size = product_center_count[p];
        int best_c = -1;
        int best_dist = 0x7fffffff;
        int best_cp = -1;
        rep(_c, pc_size){int c=pc_list[_c];
            Coordinates c_pos = center_coordinates_list[c];
            Product* cp_list = center_product_list[c];
            int cp_size = center_product_size[c];
            rep(_cp, cp_size){Product& cp=cp_list[_cp];
                if (cp.id != p) continue;
                if (cp.count == 0) continue;
                int dist = c_pos - d_pos;
                if (dist < best_dist) {
                    best_dist = dist;
                    best_c = c;
                    best_cp = _cp;
                    break;
                }
            }
        }
        delivery_center_assign[d] = best_c;
        delivery_center_dist[d] = best_dist;
        center_delivery_assign[best_c][center_delivery_count[best_c]++] = d;
        center_product_list[best_c][best_cp].count--;
    }
}

void deliver() {
    rep(c, CENTER_NUM) {
        int* cd_list = center_delivery_assign[c];
        int cd_count = center_delivery_count[c];

        msort(cd_list, 0, cd_count, cmp_d_cdist_asc);

        bool updated = true;
        while (updated) {
            updated = false;
            int loading_threshold = 50;
            static int packages[50];
            static int delivery_list[50];
            int packages_size = 0;
            rep(_cd, cd_count){int& d=cd_list[_cd];
                if (d == -1) continue;
                if (packages_size >= loading_threshold) break;
                int p = delivery_order_list[d];
                packages[packages_size] = p;
                delivery_list[packages_size] = d;
                packages_size++;
                d = -1;
                updated = true;
            }
            truckLoading(c, packages, packages_size);
            rep(i, packages_size) {
                int d = delivery_list[i];
                truckMove(d);
            }
        }
    }
}

void solve(Coordinates truckCoordinates) {
    truck_pos = truckCoordinates;
    truck_package_count = 0;

    init();
    calc_score();
    assign();
    deliver();
}
