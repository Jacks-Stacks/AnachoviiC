
//Anachovii Carpov in C++ pt 2 Electric Boogaloo
#include <iostream>
#include <cstdint>
#include <iomanip>
#include <cstring>
#include <chrono>
#include "bitboards.h"
#define ENVIROMENT64
using namespace std;
typedef uint64_t u64;
typedef uint8_t u8;
const char boardPiecePrints[][7]={{'*','p','n','b','r','q','k'},{'*','P','N','B','R','Q','K'}};
const char piecePrints[]={' ','p','n','b','r','q','k'};
const char* squarestr[]={
	"h1","g1","f1","e1","d1","c1","b1","a1",
	"h2","g2","f2","e2","d2","c2","b2","a2",
	"h3","g3","f3","e3","d3","c3","b3","a3",
	"h4","g4","f4","e4","d4","c4","b4","a4",
	"h5","g5","f5","e5","d5","c5","b5","a5",
	"h6","g6","f6","e6","d6","c6","b6","a6",
	"h7","g7","f7","e7","d7","c7","b7","a7",
	"h8","g8","f8","e8","d8","c8","b8","a8"
};
const u64 MAX_DEPTH=64;
u64 PV_TABLE[MAX_DEPTH][MAX_DEPTH];
u64 PV_LENGTH[MAX_DEPTH];

u64 ZOBRIST[2][7][64];
u64 ZOBRIST_whoPlays[2];
u64 ZOBRIST_ENpassant[64];
u64 ZOBRIST_castling[16];

const unsigned char PAWN=1;
const unsigned char KNIGHT=2;
const unsigned char BISHOP=3;
const unsigned char ROOK=4;
const unsigned char QUEEN=5;
const unsigned char KING=6;
const int32_t MVV_LVA[7][7]=
							{//N/A, P, N, B, R, Q, K
								{0, 0, 0, 0, 0, 0, 0},	//None
								{0,1500,1400,1300,1200,1100,1000},//P
								{0,2500,2400,2300,2200,2100,2000},//N
								{0,3500,3400,3300,3200,3100,3000},//B
								{0,4500,4400,4300,4200,4100,4000},//R
								{0,5500,5400,5300,5200,5100,5000},//Q
								{0,0,0,0,0,0,0}//K
							};
// PAWN MASKS FOR STATIC EVALUATION OF POSITION
const u64 FILE_MASK[64]=
	{
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7,
		0x101010101010101,0x101010101010101<<1,0x101010101010101<<2,0x101010101010101<<3,0x101010101010101<<4,0x101010101010101<<5,0x101010101010101<<6,0x101010101010101ull<<7
	};
const u64 RANK_MASK[64]=
	{
		0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
		0xffull<<8,0xffull<<8,0xffull<<8,0xffull<<8,0xffull<<8,0xffull<<8,0xffull<<8,0xffull<<8,
		0xffull<<16,0xffull<<16,0xffull<<16,0xffull<<16,0xffull<<16,0xffull<<16,0xffull<<16,0xffull<<16,
		0xffull<<24,0xffull<<24,0xffull<<24,0xffull<<24,0xffull<<24,0xffull<<24,0xffull<<24,0xffull<<24,
		0xffull<<32,0xffull<<32,0xffull<<32,0xffull<<32,0xffull<<32,0xffull<<32,0xffull<<32,0xffull<<32,
		0xffull<<40,0xffull<<40,0xffull<<40,0xffull<<40,0xffull<<40,0xffull<<40,0xffull<<40,0xffull<<40,
		0xffull<<48,0xffull<<48,0xffull<<48,0xffull<<48,0xffull<<48,0xffull<<48,0xffull<<48,0xffull<<48,
		0xffull<<56,0xffull<<56,0xffull<<56,0xffull<<56,0xffull<<56,0xffull<<56,0xffull<<56,0xffull<<56
	};
const int32_t KING_SAFETY[100]=
	{
		0,1,2,3,4,6,7,10,15,32,
		 39, 75,100,125,132,155,160,165,170,173,
		185,190,200,250,275,300,325,350,475,500,
		525,550,575,600,650,675,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700,
		700,700,700,700,700,700,700,700,700,700
	};
const u64 WHOLE_BOARD_MASK=0xffffffffffffffffull;
const u64 CENTERMASK=(0x1ull<<(0b011011))|(0x1ull<<(0b011011)+1)|
							  (0x1ull<<(0b100011))|(0x1ull<<(0b100011)+1);
const u64 ECENTERMASK=CENTERMASK|CENTERMASK<<8|CENTERMASK>>8|CENTERMASK<<1|CENTERMASK>>1|CENTERMASK<<9|CENTERMASK<<7|CENTERMASK>>9|CENTERMASK>>7;
/*
const u64 PASSED_MASK[64]=
	{
		0,0,0,0,0,0,0,0,
		0x303030303030000ull,0x707070707070000ull
	};
const u64 ISOLATED_MASK[64];
const u64 RULE_OF_SQUARE_KING[64];
const u64 RULE_OF_SQUARE_KNIGHT[64];
*/	
inline u64 countBits(u64 x){
	u64 count=0;
	while(x!=0){
		count+=1;
		x&=(x-1);
	};
	return count;
};
inline int32_t GET_MVVLVA(u64 vic,u64 attack){
	return MVV_LVA[vic][attack];
};
unsigned long long currentRandom=0x2350923;
const unsigned long long debruijn64 = 0x03f79d71b4cb0a89;
const unsigned long long index64[] = {
    0, 47,  1, 56, 48, 27,  2, 60,
   57, 49, 41, 37, 28, 16,  3, 61,
   54, 58, 35, 52, 50, 42, 21, 44,
   38, 32, 29, 23, 17, 11,  4, 62,
   46, 55, 26, 59, 40, 36, 15, 53,
   34, 51, 20, 43, 31, 22, 10, 45,
   25, 39, 14, 33, 19, 30,  9, 24,
   13, 18,  8, 12,  7,  6,  5, 63
};
const int32_t PAWN_VALUE=125;
const int32_t KNIGHT_VALUE=415;
const int32_t BISHOP_VALUE=450;
const int32_t ROOK_VALUE=750;
const int32_t QUEEN_VALUE=1250;
const int32_t PIECE_VALUES[7]={0,PAWN_VALUE,KNIGHT_VALUE,BISHOP_VALUE,ROOK_VALUE,QUEEN_VALUE,0};
const int32_t PIECE_VALUES_ENDGAME[7]={0,PAWN_VALUE*2,KNIGHT_VALUE*2,BISHOP_VALUE*2,ROOK_VALUE*2,QUEEN_VALUE*2,0};
const int32_t SOFscore=25;
const int32_t OFscore=35;
const int32_t CCscore=43;
const int32_t ECscore=32;
const int FLAG_E=0;
const int FLAG_A=1;
const int FLAG_B=2;
const int FLAG_Q=4;
const u64 TABLE_SIZE=0x100000;
typedef struct{
	u64 key;
	char depth;
	char flag;
	u64 bestmove;
	uint16_t visits;
	int32_t score;
}T_TABLE;
T_TABLE hash_table[TABLE_SIZE];
/* HASHTABLE FUNCTIONS */
u64 HASH_HITS=0;
int32_t probeHash(u64 key,u64 depth,int32_t alpha,int32_t beta,u64 *bM,bool *isPV){
	T_TABLE *entry= &hash_table[key%(TABLE_SIZE)];
	int32_t ret=0x0;
	bool test= ( entry->key==key) && ( entry->depth >= depth ) ; // sets to 1 if entry key=key and entry depth>=depth
	ret= (
		 (( entry->score ) * (entry->flag == FLAG_E)) || 
		 ( ( entry->score ) * ((entry->flag == FLAG_A) && entry->score < alpha)) || 
		 ( ( entry->score ) * ((entry->flag == FLAG_B) && entry->score > beta)) 
		 ) * test;
	ret|= 0xdeadbeef * (!test);
	entry->visits+=(entry->key==key);
	*bM=(entry->bestmove)*(entry->key==key);// if entry matches change value at bM to entry -> bestmove regardless of depth
	*isPV=(((entry->flag)==FLAG_E) || ((entry->flag)==FLAG_A)) && entry->key==key;
	HASH_HITS+=test;
	return ret;
};
void recordHash(u64 key,u64 depth,int32_t score,int hashF,u64 bestmove){
	T_TABLE *currEntry= &hash_table[key%TABLE_SIZE];
	if (currEntry->depth < (depth)){
		currEntry->key=key;
		currEntry->bestmove=bestmove;
		currEntry->score=score;
		currEntry->flag=hashF;
		currEntry->depth=depth;
		currEntry->visits=1;
	};
};
const int32_t PSVT_W[7][64]=// values written for black mirror for white (square= square ^ 0b111000)
{	//Black
	{},
	{	1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, //Pawn
		100, 100, 100, 100, 100, 100, 100, 100,
		50, 14, 25, 50, 50, 25, 14, 50,
		15, 10, 11, 12, 12, 11, 10, 15,
		5, 6, 7, 15, 13, 7, 6, 5,
		5, 3, 3, 3, 3, 3, 3, 3,
		0, 10, 10, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0
	},
	{	-30, -16, -15, -14, -14, -15, -16, -30, //Knight
		-16, 10, 10, 10, 10, 10, 10, -16,
		-15, 13, 14, 14, 14, 14, 13, -15,
		-14, 13, 14, 15, 15, 14, 13, -14,
		-14, 13, 14, 15, 15, 14, 13, -14,
		-30, 11, 13, 11, 11, 13, 11, -15,
		-16, 10, 10, 10, 10, 10, 10, -16,
		-30, -16, -15, -14, -14, -15, -16, -30
	},
	{	
	  -30, -16, -15, -14, -14, -15, -16, -30, //bishop
	  -16, 10, 10, 10, 10, 10, 10, -16,
	  -15, 13, 14, 14, 14, 14, 13, -15,
	  -14, 13, 14, 15, 15, 14, 13, -14,
	  -14, 13, 14, 15, 15, 14, 13, -14,
	   10, 13, -3, -3, -3, -3, 13, 10,
	  -16, 30, 10, 10, 10, 10, 25, -16,
	  -30, -16, -15, -14, -14, -15, -16, -30
	},
	{
	   -3, 0, 0, 0, 0, 0, 0, -3, //Rook
	  -5, 10, 10, 10, 10, 10, 10, -5,
	  -15, 0, 0, 0, 0, 0, 0, -15,
	  -14, 0, 0, 0, 0, 0, 0, -14,
	  -14, 0, 0, 0, 0, 0, 0, -14,
	  -10, 0, 0, 0, 0, 0, 0, -10,
	  -5, -5, -5, 10, 10, -5, -5, -5,
	   -3, 0, 9, 10, 10, 9, 0, -3
	},
	{},
	{
	  -5, -5, -5, -5, -5, -5, -5, -5, //King
	  -5, -4, -4, -4, -4, -4, -4, -5,
	  -5, -4, 3, 3, 3, 3, -4, -5,
	  -5, -4, 3, 5, 5, 3, -4, -5,
	  -5, -4, 3, 5, 5, 3, -4, -5,
	  -5, -4, 3, 3, 3, 3, -4, -5,
	  -5, -4, -4, -4, -4, -4, -4, -5,
	  -6, -3, -6, -6, -6, -5, -4, -6
	},
};
u64 LSB(u64 x){
   return index64[(((x ^ (x-1)) * debruijn64) >> 58)];
};
u64 BMB(u64 square,u64 blocker){
	blocker&=bishopMask[square];
	u64 numHash=(blocker*bishopMagics[square])>>bishop_relevant_bits[square];
	//numHash=(blocker*bishopMagics[square])>>bishop_relevant_bits[square];
	return bishopMoves[square][numHash];
}
u64 RMB(u64 square, u64 blocker){
	
	blocker&=rookMask[square];
	u64 numHash=(blocker*rookMagics[square])>>rook_relevant_bits[square];
	//numHash=(blocker*rookMagics[square])>>rook_relevant_bits[square];
	return rookMoves[square][numHash];
}
void printBB(u64 x){//print a unsigned long long as a bitboard
	for(int i=63;i>-1;i--){
			cout<<"  "<<(((x&(0x1ull<<i)))!=0);
			if ((i%8)==0){
				cout<<"\n";
			};
	};
	cout<<"\n";
};
u64 GRN(u64 depth){//Modifies currentRandom and then returns modified value taken from CPW who tool it from Sungrose engine
	if (depth==0){
		return currentRandom;
	};
	currentRandom^=(currentRandom<<17);
	currentRandom^=(currentRandom>>3);
	currentRandom^=(currentRandom<<7);
	currentRandom^=(currentRandom<<31);
	return currentRandom;
};
void init_Zobrist(){
	for(int i=0;i<50000;i++){
		u64 x=GRN(5);
	};
	for(int i=0;i<16;i++){
		ZOBRIST_castling[i]=GRN(5);
	};
	ZOBRIST_whoPlays[0]=GRN(5);
	ZOBRIST_whoPlays[1]=0ull;
	for(int i=0;i<2;i++){
		for(int j=0;j<7;j++){
			for(int z=0;z<64;z++){
				ZOBRIST[i][j][z]=GRN(5);
			};
		};
	};
	for(int i=0;i<2;i++){
		for(int z=0;z<64;z++){
			ZOBRIST[i][0][z]=0;
			ZOBRIST_ENpassant[z]=GRN(5);
		};
	};
	ZOBRIST_ENpassant[0]=0ull;  //when no enpassant square is present value defaults to 0
};
inline u64 ENCODE_MOVE(u64 start,u64 des,u64 cap,u64 check,u64 castling,u64 enPassant,u64 promotion,u64 attack=0x0){
	u64 x=0ull;
	x|=start;
	x|=des<<8;
	x|=cap<<16;
	x|=check<<24;//0 if move is not check
	x|=castling<<32; // castling rights if move is played
	x|=enPassant<<40;//square of capture 0 if not present
	x|=promotion<<48;
	x|=attack<<56;
	return x;
};
#define MOVE_START(x) ((x) & 0xff) 
#define MOVE_DES(x) (((x) >> 8) & 0xff) 
#define MOVE_CAP(x) (((x) >> 16) & 0xff) 
#define MOVE_CHECK(x) (((x) >> 24) & 0xff) 
#define MOVE_CASTLING(x) (((x) >> 32) & 0xff) 
#define MOVE_ENPASSANT(x) (((x) >> 40) & 0xff)
#define MOVE_PROMOTION(x) (((x) >> 48) & 0xff)
#define MOVE_ATTACK(x) (((x) >> 56) & 0xff)
#define EXTRACT_FILE(x) (x&7)
#define EXTRACT_RANK(x) ((x>>3)&7)	
struct State{
	u64 enPassant; //square of enPassant
	u64 castling;
};
int32_t MOVE_SORT_ARRAY[218];
int HISTORY_ARRAY[2][7][64];
u64 KILLER_ARRAY[MAX_DEPTH][3];
inline void RESET_HISTORY(){
	for(int i=0;i<2;i++){
		for(int j=0;j<7;j++){
			for(int z=0;z<64;z++){
				HISTORY_ARRAY[i][j][z]=0x0;
			};
		};
	};
};
inline void KILLER_ADD(u64 move,u64 ply){
	KILLER_ARRAY[ply][2]=KILLER_ARRAY[ply][1];
	KILLER_ARRAY[ply][1]=KILLER_ARRAY[ply][0];
	KILLER_ARRAY[ply][0]=move;
};
inline int HISTORY_PROBE(u64 color,u64 piece,u64 des){
	return HISTORY_ARRAY[color][piece][des];
};
inline u64 KILLER_PROBE(u64 move,u64 ply){
	return (2*(KILLER_ARRAY[ply][2]==move)+(KILLER_ARRAY[ply][1]==move)+(KILLER_ARRAY[ply][0]==move));
};
const int32_t PSVT[2304]={19,14,22,29,49,36,32,35,72,94,99,158,134,129,95,424,363,617,688,439,330,87,3313,8682,2497,1577,862,230,363,17664,14244,4075,2617,812,920,1196,8488,3439,6019,2581,2169,3866,10599,0,0,3835,10961,2551,13384,11768,0,0,0,0,0,0,0,0,0,0,0,0,0,0,29,33,146,115,167,182,37,54,146,349,506,504,368,263,134,726,854,1115,1997,485,127,71,5477,3073,1503,1220,326,161,525,5996,2240,414,1069,324,1861,1421,26163,2106,1239,1505,515,1396,4183,167,85,1097,1333,45535,1055,942,35,305,228,408,4491,12305,657,35,326,697,718,337,226,563,85,94,435,171,171,214,134,174,650,492,699,968,372,747,257,2624,1017,1420,3059,484,489,169,1873,2016,1094,7700,352,678,564,1976,6302,939,478,452,7872,1085,1982,1466,1607,1386,1151,7881,2297,6652,346,931,2008,3062,5609,7643,177,286,22889,567,15266,6133,759,137,88,1561,558,667,982,269,860,630,1290,1640,2330,2025,1210,1510,1280,1655,1715,2300,2666,2660,2565,1245,1450,1605,2210,1550,1735,1120,1720,1705,2160,1420,1440,910,915,1860,1535,865,1015,920,845,1445,1695,1200,1015,845,920,1480,1840,1270,1300,620,1185,1940,1940,1925,2761,470,945,2681,2500,2781,2370,1560,3106,4341,12735,12289,12114,6832,551,405,578,871,1617,665,698,827,784,1336,1130,1260,1336,2278,1157,1471,1347,1190,1607,1314,1087,611,2267,2840,1444,2034,1109,1001,1239,7012,3138,1347,6796,2537,1493,1866,2348,10611,1174,1498,2678,2278,2992,1677,649,833,1796,5892,2315,4864,606,221,1049,1758,8381,6439,11953,194,248,882,1937,3766,2099,1287,15,5,10,10,31,21,26,15,73,63,89,99,147,126,89,415,310,320,331,205,152,89,831,731,584,494,194,184,284,1331,1083,636,257,289,657,678,1662,836,226,610,1320,1873,1746,789,347,1778,3046,4303,3367,2567,263,4919,8939,6260,5319,3377,1957,4971,57425,5540,1909,2151,3093,1204,40,30,47,61,102,76,66,75,154,201,199,326,264,267,198,832,747,1037,1186,940,663,181,4346,7332,3477,3234,1867,472,753,11844,9802,6742,4893,1623,1919,2410,6234,4443,6051,4454,4408,6006,9409,0,0,5799,8190,4211,8360,6706,0,0,0,0,0,0,0,0,0,0,0,0,0,0,55,58,271,207,276,334,68,111,265,641,900,869,702,489,251,1331,1596,2123,2389,933,224,126,6854,5030,2839,2281,615,290,978,7182,4294,654,1833,599,2949,2683,15226,2917,1582,2415,871,2456,7658,312,151,1053,2297,22736,1973,1584,64,594,386,660,4942,13373,1167,52,447,1374,1303,593,423,759,117,144,620,269,291,344,178,294,1047,744,1039,919,602,1227,419,3180,1593,1855,3199,793,752,293,2860,3194,1818,4603,579,1019,790,3333,5277,1524,600,732,5816,1673,2939,1609,2372,1544,1921,6489,3675,6406,441,1537,2401,4871,7972,6726,283,478,10103,904,10806,7341,1266,224,140,2562,916,1043,1512,449,819,597,1252,1593,2282,1946,1154,1489,1220,1572,1647,2195,2551,2561,2448,1187,1392,1543,2146,1477,1662,1069,1668,1644,2121,1367,1386,869,870,1809,1485,824,1001,868,810,1397,1655,1175,1034,789,877,1461,1788,1243,1189,606,1146,1918,1871,1885,2684,468,915,2648,2437,2717,2304,1523,3096,4289,13623,13022,13148,7232,593,447,610,964,1490,740,762,939,866,1480,1244,1486,1513,2130,1339,1497,1515,1349,1781,1282,1155,683,2383,3085,1631,2240,1212,1151,1341,4155,3178,1548,5804,2767,1654,2094,2626,8089,1341,1574,3065,2471,3503,1986,755,948,1995,5535,2591,4708,743,249,1198,1985,8598,6645,11061,219,278,975,2249,3279,2376,1520,19,6,12,12,38,25,32,19,89,77,109,121,179,154,109,507,378,391,404,250,186,109,1014,892,712,606,237,224,346,1627,1325,776,314,353,802,828,2040,1026,278,744,1611,2294,2131,990,423,2175,3748,5277,4111,3144,326,6259,11250,7720,6513,4234,2443,6622,37217,6852,2360,2137,3882,1579,84,64,99,129,211,156,139,147,293,381,400,689,515,505,407,1433,1365,1762,1839,1679,1272,372,4811,5739,4049,4460,3108,900,1399,7487,6802,7451,6009,2758,3364,3776,3786,4187,4344,6669,6858,7657,7298,0,0,5444,7206,5263,4824,3083,0,0,0,0,0,0,0,0,0,0,0,0,0,0,91,122,477,394,491,602,127,140,499,1077,1439,1267,1134,858,426,1902,2565,3271,2788,1467,456,249,6886,5353,4199,2624,1029,552,1353,7331,5004,1142,1769,1064,3238,4204,8712,3048,1178,2502,1450,3287,7688,538,218,942,2798,13355,3120,2594,119,814,612,975,4223,9156,1544,77,577,1643,1489,946,720,755,197,273,835,474,404,569,286,418,1334,1167,1080,1000,875,1891,665,2895,2344,2102,2999,1227,1026,379,3921,4811,2605,3201,886,1177,1106,4631,4934,2245,761,1084,3810,2434,3577,1823,2105,1135,2725,5595,5087,4002,436,2047,2195,5816,6973,5368,473,419,5567,1330,6538,5779,1579,259,239,3392,1414,1759,2332,657,899,710,1399,1778,2489,2236,1352,1592,1431,1862,1894,2570,2962,2929,2865,1392,1603,1770,2398,1736,1925,1251,1868,1871,2298,1562,1584,1014,1028,2011,1676,967,1069,983,937,1578,1821,1282,1006,851,1029,1558,1992,1357,1173,663,1293,2038,2128,2056,2924,486,1030,2754,2693,2981,2566,1676,3022,4563,9722,11082,10003,5425,792,627,865,1336,1472,1012,1093,1214,1111,1951,1657,1717,1968,2413,1639,1901,2009,1655,2075,1471,1306,921,3012,3352,2139,2193,1451,1434,1780,3532,3317,1837,3223,2844,2192,2798,2965,5351,1416,1735,3584,3039,3851,2266,909,1217,2356,5262,3008,4382,757,331,1522,2509,6349,5290,6854,289,374,1259,2055,3011,2046,1370,25,8,17,17,51,34,42,25,119,102,144,161,238,204,144,672,502,519,536,331,246,144,1344,1182,944,794,314,297,459,2147,1747,1029,417,468,1063,1097,2665,1341,359,987,2136,3011,2825,1217,561,2864,4862,6908,5346,4129,413,7403,13626,9287,7794,5125,2952,6555,15723,8097,2929,1966,2486,1521,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3362,6601,4130,7580,3756,3291,0,19489,24475,12394,2685,3166,4877,7055,8716,2286,1423,827,3074,2732,4741,594,410,400,1168,1115,1551,6069,148,123,307,540,729,805,981,41,73,126,155,150,186,111,30,15,20,34,56,35,45,30,268,566,496,316,276,261,18,142,392,5501,8480,541,145,90,41578,1001,852,31889,1706,1032,265,4564,9170,1575,333,880,602,1645,2997,1100,2217,306,914,532,1280,2049,405,111,333,2043,1155,5085,240,136,191,541,1393,962,1054,83,68,145,477,481,564,399,43,35,189,153,140,181,54,79,134,1178,386,453,829,366,104,12753,767,10907,3936,1263,5164,445,2160,10541,14567,1185,2972,717,435,2279,2052,10326,590,1372,548,2150,1729,994,6970,256,1885,680,9641,2406,513,657,346,10441,936,1509,635,211,1103,630,2987,946,1283,149,311,754,550,812,1021,455,42,97,328,201,219,181,132,1588,3004,4129,16888,13363,10073,6369,2437,974,2292,2559,3159,1931,1190,857,1926,2226,2465,1485,1101,1012,567,1907,1931,1251,899,918,960,1237,1912,1532,1185,1195,824,937,1345,1593,1382,1443,928,834,1106,1790,2643,2442,965,1087,1054,1476,2090,1303,1068,1237,1879,2057,2601,2559,871,543,1134,1771,2376,1776,1031,137,142,683,1984,1668,1535,760,469,836,1954,11490,12797,9990,1091,403,6551,3974,6168,2525,6949,739,265,3163,5934,2699,1239,2938,1010,2438,2857,1423,1270,847,1882,3347,2403,1362,1301,841,2770,1964,1648,2158,1535,938,1658,1367,1591,1780,1694,678,938,979,1020,1250,1142,1336,622,311,561,872,2428,719,642,4719,59378,4399,1511,1701,5755,2377,435,7081,5800,4288,2932,1891,1055,490,4168,3818,2787,1356,785,400,4809,1891,1331,955,525,150,1466,3107,555,580,415,150,640,1386,1831,330,300,125,365,745,715,700,140,75,210,330,330,260,270,20,75,155,130,70,100,170,5,15,30,35,25,15,20,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4566,4212,2521,6415,4863,4603,0,11717,13873,8365,5325,4940,5933,5872,7934,3529,2741,1791,4958,5176,6541,1120,829,727,2285,2387,3280,6990,305,252,624,1177,1471,1517,1596,77,157,248,299,313,401,239,63,32,43,73,120,76,96,65,295,1214,998,651,578,449,40,280,677,5706,8630,938,320,206,22065,2109,1756,17634,2330,1118,612,6959,8214,3237,696,1802,837,2649,5728,2371,3082,643,1662,1117,2540,2627,850,220,693,3544,2353,7684,502,256,391,1063,2042,2017,2101,188,142,304,962,992,1116,840,80,70,378,301,285,348,112,137,238,1939,674,757,1275,685,189,5918,1445,8010,4725,1974,3834,566,3561,10431,10100,2069,2897,1314,668,3601,3657,7279,999,996,928,2781,2942,1826,4618,449,2122,1200,8106,2499,916,1123,624,8248,1538,2718,1143,375,1918,1130,3528,1535,2040,261,582,1367,819,1395,1112,809,77,164,610,336,353,318,218,1588,2947,4171,15083,14762,10921,6214,2460,971,2312,2581,3230,1947,1179,884,1980,2256,2485,1521,1084,1013,574,1908,1957,1238,906,930,954,1266,1923,1530,1156,1170,807,930,1347,1577,1358,1416,861,808,1103,1770,2620,2392,952,1069,1054,1469,2104,1300,1046,1215,1840,2031,2571,2514,839,529,1130,1772,2375,1757,1010,155,161,814,2120,1873,1540,874,610,975,2337,10125,10340,7706,1319,475,6301,4366,6506,2765,5357,890,309,3575,4614,2696,1511,2629,1243,2981,3195,1674,1483,1013,2198,3330,2834,1588,1323,970,2964,2246,1889,2486,1675,1093,1910,1555,1815,2013,1932,781,1085,1003,1160,1365,1300,1538,697,346,634,990,1868,822,725,6504,34512,5602,1879,1990,6889,3513,597,9359,7589,5637,3893,2448,1386,632,5348,4937,3594,1744,1009,514,6419,2429,1709,1230,674,192,1888,4013,713,745,533,192,825,1783,2352,424,385,160,469,957,919,899,179,96,269,424,424,334,347,25,96,199,167,89,128,218,6,19,38,44,32,19,25,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4910,2618,1260,4394,4999,4047,0,6952,7265,6146,6653,5771,5274,6131,5915,3982,4143,2763,6815,7279,7436,1612,1516,1303,3508,3811,4847,6105,576,529,1127,2017,2210,2162,2232,161,320,456,510,576,806,484,135,70,86,152,252,157,205,104,424,1380,1182,945,938,514,68,496,1068,4772,6098,1096,489,281,12632,3234,2906,9425,2505,813,784,7458,7166,3845,1243,1724,872,2766,5940,3673,3296,1137,1791,1878,3822,2852,1230,463,1165,4112,3720,7381,898,429,741,1456,2821,3294,3405,260,252,545,1544,1482,1524,1382,111,151,678,638,549,608,213,155,395,2756,1169,1302,1971,866,296,3436,1888,5450,4048,2085,2421,563,4367,7752,7277,2766,2525,1326,607,5006,4785,5916,1522,964,1387,2756,4385,2717,3613,773,1675,1744,6295,2681,1396,1429,984,5504,2233,3754,1721,623,2078,1722,3277,2238,2507,359,816,1664,1300,1517,1311,1154,117,311,880,666,574,547,347,1816,2859,4575,10320,11532,7933,4709,2740,1122,2516,2882,3469,2174,1383,927,2094,2484,2777,1626,1168,1030,634,2053,2155,1456,1016,1027,860,1357,2163,1757,1351,1416,915,1085,1533,1853,1629,1705,942,942,1271,1898,3069,2891,1130,1280,1205,1701,2361,1494,1265,1459,2226,2404,3034,3015,999,649,1304,2023,2718,2068,1220,221,229,996,1883,1955,1338,901,561,1272,2731,6926,6521,4762,1545,599,5472,4805,5667,3141,3457,867,401,3857,4144,2931,1724,1782,1376,3090,3447,2127,1642,1224,2475,3551,3477,1974,1504,1211,2782,2809,2486,3163,1953,1428,2293,2077,2423,2763,2299,959,1353,1260,1622,1838,1718,1985,920,512,901,1390,1785,1132,1035,6215,14222,6644,2457,2110,3403,2419,667,11562,9428,6840,4694,3035,1758,841,7121,6527,4787,2338,1358,692,7779,3269,2300,1646,908,259,2522,5323,960,1003,717,259,1101,2389,3165,570,519,216,631,1288,1236,1211,242,129,363,570,570,449,467,34,129,268,224,121,173,294,8,25,51,60,43,25,34};
inline u64 indexPSVT(u64 color,u64 stage,u64 piece,u64 square){
	return (color*1152)+(stage*384)+(piece*64)+square;
};
const int32_t START_MATERIAL=2*((PAWN_VALUE*8)+(KNIGHT_VALUE*2)+(BISHOP_VALUE*2)+(ROOK_VALUE*2)+(QUEEN_VALUE));
u64 SEARCH_START_TIME=0;
u64 SEARCH_TIME=0;
u64 wtime=0;
u64 btime=0;
auto binc=0;
auto winc=0;
struct Board{
	//piece position information
	u64 bitboards[2][7];
	u64 allPiece;
	u64 colorboards[2];
	u8 pieceBoard[64];
	u64 movesmade;
	u64 GAME_PHASE;
	//Material values for each side in centipawns i.e. pawn=100
	int32_t MATERIAL[2];
	bool whoPlays; //bool representing who plays white=true black=false
	bool isCheck;  //bool representing check state of position
	
	u8 castling; // char that represents the castling rights of players 0xf means both players can castle both sides
	u8 enPassant; // 0 when enPassant square not present

	u64 POSITION_ID;
	
	void init_Board(){
		castling=0xf;
		whoPlays=true;
		isCheck=false;
		GAME_PHASE=0;
		enPassant=0;
		allPiece=0xffff00000000ffffull;
		colorboards[1]=0xffffull;
		colorboards[0]=0xffff000000000000ull;
		movesmade=0;
		// init material values
		MATERIAL[0]=(PAWN_VALUE*8)+(KNIGHT_VALUE*2)+(BISHOP_VALUE*2)+(ROOK_VALUE*2)+(QUEEN_VALUE);
		MATERIAL[1]=(PAWN_VALUE*8)+(KNIGHT_VALUE*2)+(BISHOP_VALUE*2)+(ROOK_VALUE*2)+(QUEEN_VALUE);
		/*
		ENDMATERIAL[0]=(PAWN_VALUE*8*2)+(KNIGHT_VALUE*2*2)+(BISHOP_VALUE*2*2)+(ROOK_VALUE*2*2)+(QUEEN_VALUE*2);
		ENDMATERIAL[1]=(PAWN_VALUE*8*2)+(KNIGHT_VALUE*2*2)+(BISHOP_VALUE*2*2)+(ROOK_VALUE*2*2)+(QUEEN_VALUE*2);
		*/
		//init white first
		bitboards[1][0]=0x0ull;
		bitboards[1][1]=0xff00ull; //pawns
		bitboards[1][2]=0x42ull;   //knights
		bitboards[1][3]=0x24ull;   //bishop
		bitboards[1][4]=0x81ull;   //rook
		bitboards[1][5]=0x10ull;   //queen
		bitboards[1][6]=0x8ull;    //king
		
		//init black second
		bitboards[0][0]=0x0ull;
		bitboards[0][1]=0xff000000000000ull;     //pawns
		bitboards[0][2]=0x4200000000000000ull;   //knights
		bitboards[0][3]=0x2400000000000000ull;   //bishop
		bitboards[0][4]=0x8100000000000000ull;   //rook
		bitboards[0][5]=0x1000000000000000ull;   //queen
		bitboards[0][6]=0x800000000000000ull;    //king
		POSITION_ID=0;
		for(int i=0;i<64;i++){// init pieceboard
			pieceBoard[i]=0;
			for(int iHat=6;iHat>-1;iHat--){
				pieceBoard[i] = iHat;
				if (((bitboards[0][iHat]&(0x1ull<<i))||(bitboards[1][iHat]&(0x1ull<<i)))!=0){
					break;
				};
			};
		};
		POSITION_ID=setPositionID();
	};
	void printPieceBoard(){
		cout<<"\n";
		for(int i=63;i>-1;i--){
			char pieceToPrint=boardPiecePrints[(colorboards[1]&(0x1ull<<i))!=0][pieceBoard[i]];
			cout<<"  "<<pieceToPrint;
			if ((i%8)==0){
				cout<<"\n";
			};
		};
		cout<<"WHITE: "<<whoPlays<<"\n";
		cout<<"ENPASSANT: "<<(u64)enPassant<<"\n";
		cout<<"CASLING: ";
		if(castling&0x1){
			cout<<"K";
		}else{
			cout<<"-";
		};
		if(castling&0x2){
			cout<<"Q";
		}else{
			cout<<"-";
		};
		cout<<" ";
		if(castling&0x4){
			cout<<"k";
		}else{
			cout<<"-";
		};
		if(castling&0x8){
			cout<<"q";
		}else{
			cout<<"-";
		};
		int32_t eval=Evaluation(0,0,0,1+(-2*!whoPlays));
		cout<<"\n";
		cout<<"POSITION ID: 0x"<<std::hex<<POSITION_ID<<std::dec<<"\n";
		cout<<"EVALUATION: "<<eval<< "  Static Judgement,";
		if(eval<-100){
			cout<<" black is much better.";
		}else if(eval>100){
			cout<<" white is much better.";
		}else if(eval<-50){
			cout<<" black is slightly better.";
		}else if(eval>50){
			cout<<" white is slightly better.";
		}else{
			cout<<" position is equal.";
		};
		cout<<"\n";
		cout<<"BLACK MATERIAL: "<<MATERIAL[0]<<"\n";
		cout<<"WHITE MATERIAL: "<<MATERIAL[1]<<"\n\n";
	}
	inline bool MAKE_MOVE(u64 M){//makes move and returns false if move is illegal
		//return move legality
		bool moveRet=0ull;
		u64 castleSTART=31;
		u64 castleDES=31;
		movesmade+=1;
		u64 start=MOVE_START(M);
		u64 des=MOVE_DES(M);
		u64 cap=MOVE_CAP(M);
		u64 check=MOVE_CHECK(M);
		u64 cas=MOVE_CASTLING(M);
		u64 enP=MOVE_ENPASSANT(M);
		u64 pieceMoved=pieceBoard[start];
		u64 pieceCaptured=pieceBoard[des];
		u64 piecePromotion=MOVE_PROMOTION(M);
		u64 enPOffset=des-(8*((-1*!whoPlays)+(1*whoPlays)));
		u64 prCastling=castling;
		u64 prEnpassant=enPassant;
		if(cap!=0){
			MATERIAL[!whoPlays]-=PIECE_VALUES[cap];
		};
		if (whoPlays){
			if (pieceMoved==6){
				castling&=0xc;
			}else if (start==0){
				castling&=0xe;
			}else if (start==7){
				castling&=0xd;
			}
			if (des==56){
				castling&=0xb;
			}else if (des==63){
				castling&=0x7;
			}
			if ( ((start-des)==2) && pieceMoved==6 && cas==2){
				pieceBoard[0]=0;
				pieceBoard[2]=4;
				bitboards[1][4]^=0x5ull;
				colorboards[1]^=0x5ull;
				allPiece^=0x5ull;
				castleSTART=0;
				castleDES=2;
			}else if ( ((des-start)==2) && pieceMoved==6 &&cas==1){
				pieceBoard[7]=0;
				pieceBoard[4]=4;
				bitboards[1][4]^=0x90ull;
				colorboards[1]^=0x90ull;
				allPiece^=0x90ull;
				castleSTART=7;
				castleDES=4;
			}
			if ( start==0 ){
				castling&=~0x1;
			}else if( start==7){
				castling&=~0x2;
			};
			
		}else{
			if (pieceMoved==6){
				castling&=0x3;
			}else if (start==0){
				castling&=0xb;
			}else if (start==7){
				castling&=0x7;
			}
			if (des==0){
				castling&=0xe;
			}else if (des==7){
				castling&=0xd;
			}
			if (((start-des)==2)&&pieceMoved==6&&cas==2){
				pieceBoard[56]=0;
				pieceBoard[58]=4;
				bitboards[0][4]^=0x500000000000000ull;
				colorboards[0]^=0x500000000000000ull;
				allPiece^=0x500000000000000ull;
				castleSTART=56;
				castleDES=58;
			}else if (((des-start)==2)&&pieceMoved==6&&cas==1){
				pieceBoard[63]=0;
				pieceBoard[60]=4;
				bitboards[0][4]^=0x9000000000000000ull;
				colorboards[0]^=0x9000000000000000ull;
				allPiece^=0x9000000000000000ull;
				castleSTART=63;
				castleDES=60;
			}
			if ( start==56 ){
				castling&=~0x4;
			}else if( start==63){
				castling&=~0x8;
			};
			
		};
		allPiece|=(0x1ull<<des);
		allPiece&=~(0x1ull<<start);
		//adjust colorboards
		colorboards[whoPlays]|=(0x1ull<<des);
		colorboards[whoPlays]&=~(0x1ull<<start);
		colorboards[!whoPlays]&=~(0x1ull<<des);
		//adjust specific boards
		bitboards[!whoPlays][pieceCaptured]&=~((0x1ull)<<des);
		bitboards[whoPlays][pieceMoved]|=(0x1ull<<des);
		bitboards[whoPlays][pieceMoved]&=~(0x1ull<<start);
		//enpassant if played
		bitboards[!whoPlays][1]&=~((0x1ull<<enPOffset)*(enP==0xf));
		colorboards[!whoPlays]&=~((0x1ull<<enPOffset)*(enP==0xf));
		pieceBoard[enPOffset]*=(enP!=0xf);
		allPiece&=~((0x1ull<<enPOffset)*(enP==0xf));
		//set enpassant square
		enPassant=((des-8)*((des-start)==16 && pieceMoved==1))|((des+8)*((start-des)==16 && pieceMoved==1));
		
		//check if the king is now in check
		u64 kingSquare=LSB(bitboards[whoPlays][6]);
		u64 kba=BMB(kingSquare,allPiece);
		u64 kra=RMB(kingSquare,allPiece);
		u64 kna=KNIGHT_MOVES[kingSquare];
		u64 pawnAttacks=((((bitboards[0][1]&0xfefefefefefefefe)>>9)|((bitboards[0][1]&0x7f7f7f7f7f7f7f7f)>>7))*(whoPlays))|
							((((bitboards[1][1]&0x7f7f7f7f7f7f7f7f)<<9)|((bitboards[1][1]&0xfefefefefefefefe)<<7))*((!whoPlays)));
		moveRet=((kba&(bitboards[!whoPlays][3]|bitboards[!whoPlays][5]))|(kra&(bitboards[!whoPlays][4]|bitboards[!whoPlays][5]))|(pawnAttacks&(0x1ull<<kingSquare))|(bitboards[!whoPlays][2]&kna))==0;
		if(moveRet==false){
			return false;
		};
		pieceBoard[start]=0;
		pieceBoard[des]=pieceMoved;
		if (piecePromotion!=0){
			pieceBoard[des]=piecePromotion;
			bitboards[whoPlays][piecePromotion]|=0x1ull<<des;
			bitboards[whoPlays][pieceMoved]&=~(0x1ull<<des);
			MATERIAL[whoPlays]+=PIECE_VALUES[piecePromotion];
		};
		/*
			UPDATE POSITIONAL ID
		*/
		POSITION_ID^=ZOBRIST[whoPlays][pieceMoved][start];// Remove Piece
		
		POSITION_ID^=((ZOBRIST[!whoPlays][pieceCaptured][des]))*(enP!=0xf);//if not enpassant
		POSITION_ID^=(((ZOBRIST[!whoPlays][1][enPOffset]))*(enP==0xf));    //if enpassant
		POSITION_ID^=(ZOBRIST[whoPlays][4][castleSTART]*(castleSTART!=31));//castle
		POSITION_ID^=(ZOBRIST[whoPlays][4][castleDES]*(castleDES!=31));//castle
		
		POSITION_ID^=ZOBRIST[whoPlays][pieceMoved][des];// Place piece
		
		POSITION_ID^=ZOBRIST[whoPlays][1][des]*(piecePromotion!=0);
		POSITION_ID^ZOBRIST[whoPlays][piecePromotion][des]*(piecePromotion!=0);
		
		POSITION_ID^=ZOBRIST_ENpassant[prEnpassant];
		POSITION_ID^=ZOBRIST_ENpassant[enPassant];
		
		POSITION_ID^=ZOBRIST_castling[prCastling];
		POSITION_ID^=ZOBRIST_castling[castling];
		
		POSITION_ID^=ZOBRIST_whoPlays[whoPlays];
		POSITION_ID^=ZOBRIST_whoPlays[!whoPlays];
		
		whoPlays=!whoPlays;
		SET_GAME_PHASE();
		return moveRet;
	};
	inline u64 getAttackValue(u64 attack){
		return	(((bitboards[!whoPlays][1]&attack)!=0))   ||
				(((bitboards[!whoPlays][2]&attack)!=0)<<1)||
				(((bitboards[!whoPlays][3]&attack)!=0)<<2)||
				(((bitboards[!whoPlays][4]&attack)!=0)<<3)||
				(((bitboards[!whoPlays][5]&attack)!=0)<<4);
	};
	inline u64 getMoveAwayValue(u64 square,u64 type){
		u64 Ba=BMB(square,allPiece);
		u64 Ra=RMB(square,allPiece);
		u64 Na=KNIGHT_MOVES[square];
		u64 Qa=(Ra|Ba);
		u64 Ka=KING_MOVES[square];
		square=0x1ull<<square;
		u64 Pa= (((square>>9&~0x8080808080808080) | (square>>7 & ~0x101010101010101))*whoPlays)|
				(((square<<9&~0x101010101010101 ) | (square<<7 & ~0x8080808080808080))*!whoPlays);
				
		return	((bitboards[!whoPlays][1]&Pa)&&type<1)<<5|
				((bitboards[!whoPlays][2]&Na)&&type<2)<<4|
				((bitboards[!whoPlays][3]&Ba)&&type<3)<<3|
				((bitboards[!whoPlays][4]&Ra)&&type<4)<<2|
				((bitboards[!whoPlays][5]&Qa)&&type<5)<<1|
				((bitboards[!whoPlays][6]&Ka)&&type<6);
	};
	int GENERATE_MOVES(u64 (&moveList)[218]){//generates psuedo-legal moves into an array of size 218(max known move count) returns the number of moves
		u64 moveCount=0;
		u64 n=bitboards[whoPlays][2];
		u64 tempAttacks=0ull;
		u64 start=0;
		u64 des=0;
		u64 check=0;
		u64 M=0ull;
		u64 attacks=getAttacks();
		u64 nextMask=0x0ull;
		while (n!=0) {
			start=LSB(n);
			tempAttacks=KNIGHT_MOVES[start];
			tempAttacks&=~colorboards[whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				nextMask=KNIGHT_MOVES[des];
				check=((nextMask&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0,getAttackValue(nextMask));
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][3];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=BMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				nextMask=BMB(des,allPiece);
				check=((nextMask&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0,getAttackValue(nextMask));
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][4];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=RMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				nextMask=RMB(des,allPiece);
				check=((nextMask&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0,getAttackValue(nextMask));
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][5];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=RMB(start,allPiece);
			tempAttacks|=BMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				nextMask= RMB(des,allPiece)|BMB(des,allPiece);
				check=(nextMask&bitboards[!whoPlays][6])!=0;
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0,getAttackValue(nextMask));
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][6];
		start=LSB(n);
		tempAttacks=KING_MOVES[start];
		tempAttacks&=~colorboards[whoPlays];
		tempAttacks&=~attacks;
		while (tempAttacks!=0){
			des=LSB(tempAttacks);
			nextMask=KING_MOVES[des];
			M=ENCODE_MOVE(start,des,pieceBoard[des],0,0,0,0,getAttackValue(nextMask));
			moveList[moveCount]=M;
			moveCount++;
			tempAttacks&=(tempAttacks-1);
		};
		n=bitboards[whoPlays][1];
		u64 enP=0ull;
		u64 enPointer=(0x1ull<<enPassant)*(enPassant!=0);
		while (n!=0){
			start=LSB(n);
			u64 pawn=0x1ull<<start;
			tempAttacks =			(((((pawn<<8)&~allPiece)|//white pawn
									(((pawn<<16)&(0xff000000&~allPiece))&~((allPiece<<8)))|
									(((pawn&0x7f7f7f7f7f7f7f7f)<<9)&(colorboards[0]|enPointer))|
									((((pawn&0xfefefefefefefefe)<<7)&(colorboards[0]|enPointer))))*whoPlays)
									|
									((((pawn>>8)&~allPiece)|//black pawn
									(((pawn>>16)&(0xff00000000&~allPiece))&~((allPiece>>8)))|
									(((pawn&0x7f7f7f7f7f7f7f7f)>>7)&(colorboards[1]|enPointer))|
									((((pawn&0xfefefefefefefefe)>>9)&(colorboards[1]|enPointer))))*!whoPlays));
			tempAttacks&=~colorboards[whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				pawn=(0x1ull<<des);
				
				nextMask=			(((((pawn&0x7f7f7f7f7f7f7f7f)<<9)&(colorboards[0]))|
									((((pawn&0xfefefefefefefefe)<<7)&(colorboards[0]))))*whoPlays)
									|
									(((((pawn&0x7f7f7f7f7f7f7f7f)>>7)&(colorboards[1]))|
									((((pawn&0xfefefefefefefefe)>>9)&(colorboards[1]))))*!whoPlays);
				check=(nextMask&bitboards[!whoPlays][6])!=0;
				if ((des>55) || (des<7)){
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,5);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,4);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,3);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,2);
					moveCount++;
				}else{
					enP=0xf*(0!=((0x1ull<<des)&enPointer));
					moveList[moveCount]=moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des]+(1*(enP==0xf)),check,0,enP,0,getAttackValue(nextMask));;
					enP=0ull;
					moveCount++;
				}
				tempAttacks&=(tempAttacks-1);
			};
			n&=n-1;
		};
		//castles handed non iteratively with branches
		if (whoPlays) {//white
			if ((castling & 0x1) !=0){//king
				if(((attacks&0xe)|(allPiece&(0x6)))==0){
					moveList[moveCount]=ENCODE_MOVE(3,1,0,0,2,0,0);
					moveCount++;
				}
			}
			if ((castling & 0x2) !=0){//queen
				if(((attacks&0x38)|(allPiece&(0x70)))==0){
					moveList[moveCount]=ENCODE_MOVE(3,5,0,0,1,0,0);
					moveCount++;
				}
			}
		}else{//black
			if ((castling & 0x4) !=0){//king
				if(((attacks&0xe00000000000000)|(allPiece&(0x600000000000000)))==0){
					moveList[moveCount]=ENCODE_MOVE(59,57,0,0,2,0,0);
					moveCount++;
				}
			}
			if ((castling & 0x8) !=0){//queen
				if(((attacks&0x3800000000000000)|(allPiece&(0x7000000000000000)))==0){
					moveList[moveCount]=ENCODE_MOVE(59,61,0,0,1,0,0);
					moveCount++;
				}
			}
		}
		
		return moveCount;
	};
	int GENERATE_MOVES_Q(u64 (&moveList)[218]){//generates psuedo-legal moves into an array of size 218(max known move count) returns the number of moves
		u64 moveCount=0;
		u64 n=bitboards[whoPlays][2];
		u64 tempAttacks=0ull;
		u64 start=0;
		u64 des=0;
		u64 check=0;
		u64 M=0ull;
		u64 attacks=getAttacks();
		while (n!=0) {
			start=LSB(n);
			tempAttacks=KNIGHT_MOVES[start];
			tempAttacks&=~colorboards[whoPlays];
			tempAttacks&=colorboards[!whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				check=((KNIGHT_MOVES[des]&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0);
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][3];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=BMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			tempAttacks&=colorboards[!whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				check=((BMB(des,allPiece)&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0);
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][4];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=RMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			tempAttacks&=colorboards[!whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				check=((RMB(des,allPiece)&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0);
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][5];
		while (n!=0) {
			start=LSB(n);
			tempAttacks=RMB(start,allPiece);
			tempAttacks|=BMB(start,allPiece);
			tempAttacks&=~colorboards[whoPlays];
			tempAttacks&=colorboards[!whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				check=(((RMB(des,allPiece)|BMB(des,allPiece))&bitboards[!whoPlays][6])!=0);
				M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0);
				moveList[moveCount]=M;
				moveCount++;
				tempAttacks&=(tempAttacks-1);
			}
			n&=(n-1);
		};
		n=bitboards[whoPlays][6];
		start=LSB(n);
		tempAttacks=KING_MOVES[start];
		tempAttacks&=~colorboards[whoPlays];
		tempAttacks&=colorboards[!whoPlays];
		while (tempAttacks!=0){
			des=LSB(tempAttacks);
			M=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,0);
			moveList[moveCount]=M;
			moveCount++;
			tempAttacks&=(tempAttacks-1);
		};
		n=bitboards[whoPlays][1];
		u64 enP=0ull;
		u64 enPointer=(0x1ull<<enPassant)*(enPassant!=0);
		while (n!=0){//en passant
			start=LSB(n);
			u64 pawn=0x1ull<<start;
			tempAttacks =			(((((pawn<<8)&~allPiece)|//white pawn
									(((pawn<<16)&(0xff000000&~allPiece))&~((allPiece<<8)))|
									(((pawn&0x7f7f7f7f7f7f7f7f)<<9)&(colorboards[0]|enPointer))|
									((((pawn&0xfefefefefefefefe)<<7)&(colorboards[0]|enPointer))))*whoPlays)
									|
									((((pawn>>8)&~allPiece)|//black pawn
									(((pawn>>16)&(0xff00000000&~allPiece))&~((allPiece>>8)))|
									(((pawn&0x7f7f7f7f7f7f7f7f)>>7)&(colorboards[1]|enPointer))|
									((((pawn&0xfefefefefefefefe)>>9)&(colorboards[1]|enPointer))))*!whoPlays));
			tempAttacks&=~colorboards[whoPlays];
			tempAttacks&=colorboards[!whoPlays];
			while (tempAttacks!=0){
				des=LSB(tempAttacks);
				pawn=(0x1ull<<des);
				check=			((	(((((pawn&0x7f7f7f7f7f7f7f7f)<<9)&(colorboards[0]))|
									((((pawn&0xfefefefefefefefe)<<7)&(colorboards[0]))))*whoPlays)
									|
									(((((pawn&0x7f7f7f7f7f7f7f7f)>>7)&(colorboards[1]))|
									((((pawn&0xfefefefefefefefe)>>9)&(colorboards[1]))))*!whoPlays)
								)&bitboards[!whoPlays][6])!=0;
				if ((des>55) || (des<7)){
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,5);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,4);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,3);
					moveCount++;
					moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des],check,0,0,2);
					moveCount++;
				}else{
					enP=0xf*(0!=((0x1ull<<des)&enPointer));
					moveList[moveCount]=moveList[moveCount]=ENCODE_MOVE(start,des,pieceBoard[des]+(1*(enP==0xf)),check,0,enP,0);
					enP=0ull;
					moveCount++;
				}
				tempAttacks&=(tempAttacks-1);
			};
			n&=n-1;
		};
			
		return moveCount;
	};
	inline void SET_GAME_PHASE(){
		GAME_PHASE=(1*(movesmade>15))+(1*((START_MATERIAL-(MATERIAL[0]+MATERIAL[1]))>1000));
	};
	u64 getAttacks(){
		u64 i=0x0;
		u64 j=0x0;
		u64 tempAttacks=0x0ull;
		u64 encodeTemp=0x0;
		bool w2p= !whoPlays;
		u64 kingSquare=LSB(bitboards[!whoPlays][6]);
		u64 ap = allPiece&~(0x1ull<<LSB(bitboards[whoPlays][6]));
		//special moves will be handled last.
		u64 n=bitboards[w2p][2];
		while (n != 0) {//knight
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=KNIGHT_MOVES[i];
		}
		n=bitboards[w2p][3];
		while (n != 0) {//bishop
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=BMB(i,ap);
		}
		n=bitboards[w2p][4];
		while (n != 0) {//Rook
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=RMB(i,ap);
		}
		n=bitboards[w2p][5];
		while (n != 0) {//Queen
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=BMB(i,ap);
			tempAttacks|=RMB(i,ap);
		}
		tempAttacks|=KING_MOVES[kingSquare];
		u64 tempEP=bitboards[w2p][1];
		if (whoPlays){
			tempAttacks|=(tempEP&0xfefefefefefefefe)>>9;
			tempAttacks|=(tempEP&0x7f7f7f7f7f7f7f7f)>>7;
		}else{
			tempAttacks|=(tempEP&0xfefefefefefefefe)<<7;
			tempAttacks|=(tempEP&0x7f7f7f7f7f7f7f7f)<<9;
		}
		
		return tempAttacks;
	}
	u64 getAttacksQ(){
		u64 i=0x0;
		u64 j=0x0;
		u64 tempAttacks=0x0ull;
		u64 encodeTemp=0x0;
		bool w2p= whoPlays;
		u64 kingSquare=LSB(bitboards[whoPlays][6]);
		u64 ap=allPiece;
		u64 n=bitboards[w2p][2];
		while (n != 0) {//knight
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=KNIGHT_MOVES[i];
		}
		n=bitboards[w2p][3];
		while (n != 0) {//bishop
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=BMB(i,ap);
		}
		n=bitboards[w2p][4];
		while (n != 0) {//Rook
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=RMB(i,ap);
		}
		n=bitboards[w2p][5];
		while (n != 0) {//Queen
			i=LSB(n);
			n&=(n-1);
			tempAttacks|=BMB(i,ap);
			tempAttacks|=RMB(i,ap);
		}
		tempAttacks|=KING_MOVES[kingSquare];
		u64 tempEP=bitboards[w2p][1];
		if (whoPlays){
			tempAttacks|=(tempEP&0xfefefefefefefefe)<<7;
			tempAttacks|=(tempEP&0x7f7f7f7f7f7f7f7f)<<9;
		}else{
			tempAttacks|=(tempEP&0xfefefefefefefefe)>>9;
			tempAttacks|=(tempEP&0x7f7f7f7f7f7f7f7f)>>7;
		}
		tempAttacks&=colorboards[!whoPlays];
		return tempAttacks;
	};
	u64 isCheck_m(){
		u64 kingSquare=LSB(bitboards[whoPlays][6]);
		u64 kba=BMB(kingSquare,allPiece);
		u64 kra=RMB(kingSquare,allPiece);
		u64 kna=KNIGHT_MOVES[kingSquare];
		u64 pawnAttacks=((((bitboards[0][1]&0xfefefefefefefefe)>>9)|((bitboards[0][1]&0x7f7f7f7f7f7f7f7f)>>7))*(whoPlays))|
							((((bitboards[1][1]&0x7f7f7f7f7f7f7f7f)<<9)|((bitboards[1][1]&0xfefefefefefefefe)<<7))*((!whoPlays)));
		return ((kba&(bitboards[!whoPlays][3]|bitboards[!whoPlays][5]))|(kra&(bitboards[!whoPlays][4]|bitboards[!whoPlays][5]))|(pawnAttacks&(0x1ull<<kingSquare))|(bitboards[!whoPlays][2]&kna));
	};
	inline void sortMoves(u64 moveCount,u64 (&moveList)[218],u64 ply,u64 hashMOVE){
		u64 capCount=0;
		u64 checkCount=0;
		u64 moveTemp=0;
		u64 M=0;
		u64 highestValue=0;
		u64 highestIndex=0;
		u64 killerIndex=0;
		u64 PVindex=0;
		u64 phase=(movesmade>=15)+(movesmade>=35);
		bool hashFound=false;
		if(hashMOVE!=0){
			for(int i=0;i<moveCount;i++){//hashMOVE sort
				if (moveList[i]==hashMOVE){
					M=moveList[0];
					moveList[i]=M;
					moveList[0]=hashMOVE;
					PVindex++;
					hashFound=true;
					break;
				};
			};
		};
		for(int i=hashFound; i<moveCount;i++){
			MOVE_SORT_ARRAY[i]=0;
		};
		for(int i=hashFound;i<moveCount;i++){//pv sort
			for(int j=0;j<PV_LENGTH[ply];j++){
				if(moveList[i]==PV_TABLE[ply][j]){
					M=moveList[i];
					moveList[i]=moveList[PVindex];
					moveList[PVindex]=M;
					PVindex++;
					MOVE_SORT_ARRAY[i]=250000;
					break;
					
				};
			};
		};
		for(int i=hashFound;i<moveCount;i++){//Assign values
			M=moveList[i];
			u64 moveAway=getMoveAwayValue(MOVE_START(M),pieceBoard[MOVE_START(M)]);
			MOVE_SORT_ARRAY[i]+=(((150000)+(9-pieceBoard[MOVE_START(M)]))*(MOVE_CHECK(M)!=0))+ //Check
								(((120000)+(MOVE_PROMOTION(M)))*(MOVE_PROMOTION(M)!=0))+
								(((100000)+GET_MVVLVA(MOVE_CAP(M),pieceBoard[MOVE_START(M)]))*(MOVE_CAP(M)!=0))+//Capture
								(((64000 + MOVE_ATTACK(M))*MOVE_ATTACK(M)))+ //Attack
								(((63000 -( ( (
												moveAway& 
												getMoveAwayValue(MOVE_DES(M),pieceBoard[MOVE_START(M)])
											) ) )
								))*(moveAway!=0))+
											
								(((65000)*MOVE_CASTLING(M)))+  //Castling
								(( 50000+KILLER_PROBE(M,ply))*(KILLER_PROBE(M,ply)!=0))+		//Killer
								(((HISTORY_PROBE(whoPlays,pieceBoard[MOVE_START(M)],MOVE_DES(M)))));//+//History and PSVT
								//PSVT[indexPSVT(whoPlays,GAME_PHASE,pieceBoard[MOVE_START(M)],MOVE_DES(M))]);
		};
		for(int i=hashFound;i<moveCount;i++){//Sort values
			highestValue=MOVE_SORT_ARRAY[i];
			highestIndex=i;
			for(int j=i;j<moveCount;j++){
				if(MOVE_SORT_ARRAY[j]>highestValue){
					highestIndex=j;
					highestValue=MOVE_SORT_ARRAY[j];
				};
			};
			M=moveList[i];
			moveList[i]=moveList[highestIndex];
			moveList[highestIndex]=M;
			MOVE_SORT_ARRAY[highestIndex]=MOVE_SORT_ARRAY[i];
			MOVE_SORT_ARRAY[i]=highestValue;
		};
	};
	inline int MVV_LVA_CHECK(u64 M){
		return 0;
	};
	inline void sortMovesQ(u64 moveCount,u64 (&moveList)[218],u64 ply){
		u64 capCount=0;
		u64 checkCount=0;
		u64 moveTemp=0;
		u64 M=0;
		u64 highestValue=0;
		u64 highestIndex=0;
		u64 killerIndex=0;
		u64 PVindex=0;
		
		for(int i=PVindex;i<moveCount;i++){//Assign quiet values
			M=moveList[i];
			MOVE_SORT_ARRAY[i]= (((1500000)+(9-pieceBoard[MOVE_DES(M)]))*(MOVE_CHECK(M)!=0))+	//Check
								(((1000000)+GET_MVVLVA(MOVE_CAP(M),pieceBoard[MOVE_START(M)]))*(MOVE_CAP(M)!=0));
		};
		for(int i=PVindex;i<moveCount;i++){//Sort quiet values
			highestValue=MOVE_SORT_ARRAY[i];
			highestIndex=i;
			for(int j=i;j<moveCount;j++){
				if(MOVE_SORT_ARRAY[j]>highestValue){
					highestIndex=j;
					highestValue=MOVE_SORT_ARRAY[j];
				};
			};
			M=moveList[i];
			moveList[i]=moveList[highestIndex];
			moveList[highestIndex]=M;
			MOVE_SORT_ARRAY[highestIndex]=MOVE_SORT_ARRAY[i];
			MOVE_SORT_ARRAY[i]=highestValue;
		};
	};
	u64 setPositionID(){
		u64 POS=0;
		POS^=ZOBRIST_ENpassant[enPassant];
		POS^=ZOBRIST_castling[castling];
		POS^=ZOBRIST_whoPlays[whoPlays];
		for(int i=0;i<2;i++){
			for(int j=1;j<7;j++){
				u64 n=bitboards[i][j];
				while (n!=0){
					u64 square=LSB(n);
					POS^=ZOBRIST[i][j][square];
					n&=(n-1);
				};
			};
		};
		return POS;
	};
	inline u64 whiteKingSafetyMask(){
		u64 square=LSB(bitboards[1][6]);
		u64 mask=KING_MOVES[square] | (0x1ull<<square);
	mask|=(mask<<8)|(mask<<16)|(mask<<24);
		return mask;
	};
	inline u64 blackKingSafetyMask(){
		u64 square=LSB(bitboards[0][6]);
		u64 mask=KING_MOVES[square] | (0x1ull<<square);
		mask|=(mask>>8)|(mask>>16)|(mask>>24);
		return mask;
	};

	inline int32_t D_AND_B(){
		int32_t eval=0;
		u64 tempAttacks=0;
		u64 n=0;
		/* detect whites fork debuff first */
		for(int i=0; i<64;i++){
			tempAttacks=KNIGHT_MOVES[i] & colorboards[1];
			if (tempAttacks!=0){
				tempAttacks&=(tempAttacks-1);
			};
			while(tempAttacks!=0){
				eval-=5;
				tempAttacks&=(tempAttacks-1);
			};
			
		};
		for(int i=0; i<64;i++){
			tempAttacks=KNIGHT_MOVES[i] & colorboards[0];
			if (tempAttacks!=0){
				tempAttacks&=(tempAttacks-1);
			};
			while(tempAttacks!=0){
				eval+=5;
				tempAttacks&=(tempAttacks-1);
			};
			
		};
		/* Mobility scores */
		
		int32_t beval=0;
		int32_t weval=0;
		
		int32_t blackKingSafety=0;
		int32_t blackKingAttackers=0;
		int32_t whiteKingSafety=0;
		int32_t whiteKingAttackers=0;
		u64 whiteKingMask=whiteKingSafetyMask();
		u64 blackKingMask=blackKingSafetyMask();
		int32_t *tempMob=&beval;
		
		u64 *tempMask=&whiteKingMask;
		int32_t *tempKingAttackers=&whiteKingAttackers;
		u64 kingAttacksTemp=0;
		int32_t centerControlW=0;
		int32_t centerControlB=0;
		int32_t *centerControlTemp=&centerControlB;
		for(int i=0;i<2;i++){
			u64 square=0;
			u64 n=bitboards[i][2];
			while (n != 0) {//knight
				square=LSB(n);
				n&=(n-1);
				tempAttacks|=KNIGHT_MOVES[i];
				kingAttacksTemp=tempAttacks;
				kingAttacksTemp&=*tempMask;
				tempKingAttackers+= 2 * countBits(kingAttacksTemp);
				centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
				centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
				while(tempAttacks!=0){
					tempMob+=2;
					tempAttacks&=(tempAttacks-1);
				};
			}
			n=bitboards[i][3];
			while (n != 0) {//bishop
				square=LSB(n);
				n&=(n-1);
				tempAttacks|=BMB(square,allPiece);
				kingAttacksTemp=tempAttacks;
				kingAttacksTemp&=*tempMask;
				tempKingAttackers+= 2 * countBits(kingAttacksTemp);
				centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
				centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
				while(tempAttacks!=0){
					tempMob+=2;
					tempAttacks&=(tempAttacks-1);
				};
			}
			n=bitboards[i][4];
			while (n != 0) {//Rook
				square=LSB(n);
				n&=(n-1);
				tempAttacks|=RMB(square,allPiece);
				kingAttacksTemp=tempAttacks;
				kingAttacksTemp&=*tempMask;
				tempKingAttackers+= 3 * countBits(kingAttacksTemp);
				centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
				centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
				while(tempAttacks!=0){
					tempMob+=2;
					tempAttacks&=(tempAttacks-1);
				};
			}
			n=bitboards[i][5];
			while (n != 0) {//Queen
				square=LSB(n);
				n&=(n-1);
				tempAttacks|=BMB(square,allPiece);
				tempAttacks|=RMB(square,allPiece);
				kingAttacksTemp=tempAttacks;
				kingAttacksTemp&=*tempMask;
				tempKingAttackers+= 5 * countBits(kingAttacksTemp);
				centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
				centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
				while(tempAttacks!=0){
					tempMob+=2;
					tempAttacks&=(tempAttacks-1);
				};
			}
			tempMob=&weval;
			tempKingAttackers=&blackKingAttackers;
			tempMask=&blackKingMask;
			centerControlTemp=&centerControlW;
		};
		if(blackKingAttackers>99){
			blackKingAttackers=99;
		};
		if(whiteKingAttackers>99){
			whiteKingAttackers=99;
		};
		
		tempAttacks=((bitboards[0][1]>>7)&~FILE_MASK[0])|((bitboards[0][1]>>9)&~FILE_MASK[7]);
		centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
		centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
		
		tempAttacks=((bitboards[1][1]<<7)&~FILE_MASK[0])|((bitboards[1][1]<<9)&~FILE_MASK[7]);
		centerControlTemp+=CCscore*countBits(tempAttacks&CENTERMASK);
		centerControlTemp+=ECscore*countBits(tempAttacks&ECENTERMASK);
		
		eval+= KING_SAFETY[blackKingAttackers];
		eval-=KING_SAFETY[whiteKingAttackers];
		eval+=weval-beval;
		eval+=centerControlW-centerControlB;
		return eval;
	};
	int32_t Evaluation(int32_t ply,int32_t alpha,int32_t beta,int32_t color){//Value of evaluation will get smaller further from root
		// Declare eval value
		/*
			TO DO: 
				Add hanging modifier
				Doubled pawn detection
		*/
		int32_t eval = (MATERIAL[1]-MATERIAL[0]);// | ((ENDMATERIAL[1]-ENDMATERIAL[0])*(GAME_PHASE==2));
		eval+=(-15*(color==-1))+(15*(color==1));
		if(is_drawInsuff()){
			return 0;
		};
		for(int i=0;i<64;i++){
			if ((colorboards[1]&(0x1ull<<i))!=0){
				eval+=PSVT_W[pieceBoard[i]][i^0b111000];
				//eval+=PSVT[indexPSVT(1,phase,pieceBoard[i]-1,i)];
			}else if ((colorboards[0]&(0x1ull<<i))!=0){
				eval-=PSVT_W[pieceBoard[i]][i];
				//eval-=PSVT[indexPSVT(0,phase,pieceBoard[i]-1,i)];
			};
		};
		int32_t blackIsCastled=((55*(LSB(bitboards[0][6])==62))+(50*(LSB(bitboards[0][6])==61))
							+
							(60*(LSB(bitboards[0][6])==57)));
							
		int32_t whiteIsCastled=(55*(LSB(bitboards[1][6])==6))+(50*(LSB(bitboards[1][6])==5))
							+
							(60*(LSB(bitboards[1][6])==1));
		/* DEBUFFS AND BUFFS */
		eval+=D_AND_B();
		eval-=blackIsCastled;
		eval+=whiteIsCastled;
		/* FILE CHECKS */
		u64 tempPiece=bitboards[0][4];
		u64 square=0;
		while(tempPiece!=0){
			square=LSB(tempPiece);
			//semi open
			if( (FILE_MASK[square] & bitboards[0][1])!=0){
				eval-=SOFscore;
			};
			if( (FILE_MASK[square] & (bitboards[1][1]|bitboards[0][1]))!=0){
				eval-=OFscore;
			};
			tempPiece&=tempPiece-1;
		};
		tempPiece=bitboards[1][4];
		while(tempPiece!=0){
			square=LSB(tempPiece);
			//semi open
			if( (FILE_MASK[square] & bitboards[1][1] )!=0){
				eval+=SOFscore;
			};
			//open file
			if( (FILE_MASK[square] & (bitboards[1][1]|bitboards[0][1]))!=0){
				eval+=OFscore;
			};
			tempPiece&=tempPiece-1;
		};
		return eval;
	};
	int UCI_MOVE(char* M){//returns -1 if loop defaults
		M+=1;//increment M by 1 to remove leading whitespace
		u64 start=0;
		u64 des=0;
		u64 cap=0;
		u64 promotes=0;
		u64 enP=0ull;
		u64 enPointer=(0x1ull<<enPassant)*(enPassant!=0);
		for(start=0;start<64;start++){
			if(M[0]==squarestr[start][0] && M[1]==squarestr[start][1]){
				break;
			};
		};
		for(des=0;des<64;des++){
			if(M[2]==squarestr[des][0] && M[3]==squarestr[des][1]){
				break;
			};
		};
		//printf("%d %d %x\n",start,des,M[4]);
		if((int)M[4]!=0xa && M[4] != ' '){// Cast value at M[4] to int and compare to 0xa
			for(promotes=0;promotes<7;promotes++){
				if(M[4]==piecePrints[promotes]){
					break;
				};
			};
		};
		//if move is enpassant handle accordingly
		enP=0xf*(0!=((0x1ull<<des)&enPointer));
		if(start==des){
			//printf("BREAK UCI MOVE\n");
			return -1;
		};
		u64 cas=0;
		if(pieceBoard[start]==6 && (((start-des)==2) || ((des-start)==2))){
			cas = (2*((start-des)==2)) | (1*((des-start)==2));
		};
		MAKE_MOVE(ENCODE_MOVE(start,des,pieceBoard[des]+(1*(enP==0xf)),0,cas,enP,promotes));
		return 1;
	};
	bool is_drawInsuff(){//Detects if material is draw			//  White Mat v.s. Black Mat
		return  ((MATERIAL[0]+MATERIAL[1])==0)||                //KvsK
				((MATERIAL[1]==KNIGHT_VALUE)&&(MATERIAL[0]==0))||//KvsKN
				((MATERIAL[0]==KNIGHT_VALUE)&&(MATERIAL[1]==0))||//KNvsK
				
				((MATERIAL[1]==BISHOP_VALUE)&&(MATERIAL[0]==0))||//KBvsK
				((MATERIAL[0]==BISHOP_VALUE)&&(MATERIAL[1]==0))||//KvsKB
				
				((MATERIAL[0]==BISHOP_VALUE)&&(MATERIAL[1]==BISHOP_VALUE))||//KBvsKB
				((MATERIAL[0]==KNIGHT_VALUE)&&(MATERIAL[1]==KNIGHT_VALUE))||//KNVSKN
				
				((MATERIAL[0]==KNIGHT_VALUE)&&(MATERIAL[1]==BISHOP_VALUE))||//KNVSKN
				((MATERIAL[1]==KNIGHT_VALUE)&&(MATERIAL[0]==BISHOP_VALUE));//KNVSKN
	};
	int32_t materialDiff(){
		return MATERIAL[1]-MATERIAL[0];
	};
	int32_t makeStatic(){//return a static evaluation for a given position


	};
};
inline bool isDrawRepetition(u64 hash, u64 (&moveHash)[218],u64 drawPly){ //return true if 
	u64 count=0;
	for(int i=0;i<drawPly;i++){
		if(moveHash[i]==hash){
			count+=1;
			if(count>=3){
				return true;
			};
		};
	};
	return false;
};
inline void printMOVE(u64 M){
	cout<<squarestr[MOVE_START(M)]<<squarestr[MOVE_DES(M)]<<piecePrints[MOVE_PROMOTION(M)]<<" ";
};
inline void printMOVEValues(u64 (&moveStack)[218],u64 moveCount){
	for(int i=0;i<moveCount;i++){
		printMOVE(moveStack[i]);
		cout<<MOVE_SORT_ARRAY[i];
		cout<<"\n";
	};
};
u64 NODES_SEARCHED=0;
u64 CUT_NODES=0;
u64 QNODES_SEARCHED=0;
u64 HIGHEST_PLY=0;
u64 HASH_MOVES_MADE=0;
inline bool CHECK_TIME(){//returns true if check time fails
	auto time = std::chrono::system_clock::now(); // get the current time
	auto since_epoch = time.time_since_epoch(); // get the duration since epoch
	auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(since_epoch);
	u64 currentTime=millis.count();
	return((currentTime-SEARCH_START_TIME)>(SEARCH_TIME));
};
inline u64 TIME_USED(){//return time used in milliseconds
	auto time = std::chrono::system_clock::now(); // get the current time
	auto since_epoch = time.time_since_epoch(); // get the duration since epoch
	auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(since_epoch);
	u64 currentTime=millis.count();
	return(currentTime-SEARCH_START_TIME);
};

int32_t QSearch(Board board1,u64 (&moveStack)[MAX_DEPTH][218],int32_t alpha,int32_t beta,int32_t color,u64 seldepth,u64 ply){
	int32_t score;
	QNODES_SEARCHED+=1;
	NODES_SEARCHED+=1;
	bool isPV=false;
	u64 hashMOVE=0;
	int32_t standPat=board1.Evaluation(ply+1,alpha,beta,color)*color;
	if(standPat>=beta){
		return standPat;
	};
	if(alpha<standPat){
		alpha=standPat;
	};
	if ((board1.getAttacksQ()==0) || ply>=MAX_DEPTH){
      return board1.Evaluation(ply+1,alpha,beta,color)*color;           /* leaf node */
	};
	PV_LENGTH[ply]=ply;
	u64 moveCount=board1.GENERATE_MOVES_Q(moveStack[ply]);
	board1.sortMoves(moveCount,moveStack[ply],ply,hashMOVE);
	Board board2;
	u64 M=0;
	u64 bM;
	u64 FLAG=FLAG_E;
	int32_t bestScore=-2147483647;
	bool movePlayed=false;
	bool reductionCond= standPat < (2*PAWN_VALUE);
    for (u64 i = 0; i < moveCount; i++) {
		M=moveStack[ply][i];
		if( reductionCond &&(PIECE_VALUES[board1.pieceBoard[MOVE_DES(M)]] < KNIGHT_VALUE) && movePlayed){
			CUT_NODES+=1;
			continue;
		};
		board2=board1;
		if(board2.MAKE_MOVE(M)){
			movePlayed=true;
			score = -QSearch(board2,moveStack, -beta, -alpha,-color,seldepth,ply+1);
			if(SEARCH_TIME!=0 && CHECK_TIME()){
				return 0xdeadbeef;
			};
			if(score>bestScore){bestScore=score;};
			if (score>alpha){
				FLAG=FLAG_A;
				bM=M;
				alpha=score;
				PV_TABLE[ply][ply]=M;
				for (int next_ply = ply + 1; next_ply < PV_LENGTH[ply + 1]; next_ply++){
                // copy move from deeper ply into a current ply's line
					PV_TABLE[ply][next_ply] = PV_TABLE[ply + 1][next_ply];
				}
				// adjust PV length
				PV_LENGTH[ply]=PV_LENGTH[ply+1];
				if(score>=beta){
					CUT_NODES+=1;
					beta=score;
					bM=M;
					FLAG=FLAG_B;
					break;
				};
			};
		};
    };
	//recordHash(board1.POSITION_ID,1,bestScore,FLAG,bM);
    return bestScore;
};
int32_t negaScout(Board board1,u64 (&moveStack)[MAX_DEPTH][218],int32_t alpha,int32_t beta,int32_t color,u64 depth,u64 seldepth,u64 ply,u64 (&drawHash)[218],u64 drawPly,bool wasCapture=false){                     /* compute minimax value of position p */
	int32_t score;
	PV_LENGTH[ply]=ply;
	u64 checkState=board1.isCheck_m();
	u64 hashMOVE=0x0;
	bool isPV=true;
	int32_t staticEval=board1.Evaluation(ply+1,alpha,beta,color)*color;
	if(checkState!=0 && depth==0 && ply<=seldepth){//check extension
		return negaScout(board1,moveStack, alpha, beta,color,1,seldepth,ply,drawHash,drawPly);
	};
	/* Transposition Retrieval */
	u64 key=board1.POSITION_ID;
	T_TABLE *entry= &hash_table[key%(TABLE_SIZE)];
	if(entry->key==key && entry->depth > depth){
		HASH_HITS+=1;
		hashMOVE=entry->bestmove;
		entry->visits++;
		if(entry->flag == FLAG_E){
			return entry->score;
		}else if(entry->flag == FLAG_A && entry->score > alpha){
			isPV=true;
			alpha=entry->score;
		}else if (entry->flag==FLAG_B && entry->score < beta){
			isPV=false;
			beta=entry->score;
		};
		if(alpha >= beta){
			return entry->score;
		};
	};


	if( !isPV && staticEval < alpha - KNIGHT_VALUE * depth * depth && ply>0){// Razor
		return QSearch(board1,moveStack, alpha, beta, color,seldepth,ply);
	};

	if( depth==0 || (ply>=seldepth && checkState==0)){
      return QSearch(board1,moveStack, alpha, beta, color, seldepth, ply);  /* leaf node */
	};
	/*
	if(depth >=3 && checkState==0){
		Board nullBoard=board1;
		if(int32_t nullValue=-negaScout(board1,moveStack, -beta, -alpha, -color,depth-3,seldepth,ply,drawHash,drawPly)>=beta){
			CUT_NODES+=1;
			return nullValue;
		};
	};*/
	if( !isPV && (depth>1) && (depth < 4) && ply>1){//reduce depth of search for non PV nodes further when [ 1 < depth < 4 ]
		depth-= depth-2;
	};
	/*
	if( !isPV && depth >= 6 && ply>0){
		int32_t bound=(200 * 100 + beta - 36) / (30);
		if(int32_t cutVal=negaScout(board1,moveStack, -bound-1, bound, color,depth-6,seldepth,ply,drawHash,drawPly)>=bound){
			CUT_NODES+=1;
			return beta;
		};
		bound= (-200 * 100 + alpha - 36) / (30);
		if(int32_t cutVal=negaScout(board1,moveStack, bound+1, bound, color,depth-6,seldepth,ply,drawHash,drawPly)<=bound){
			CUT_NODES+=1;
			return alpha;
		};
	};
	*/
	u64 moveCount=board1.GENERATE_MOVES(moveStack[ply]);
	board1.sortMoves(moveCount,moveStack[ply],ply,hashMOVE);
	Board board2;
	u64 M=0;
	u64 bM;
	u64 legalMoves=0;
	u64 LMRd=0;
	u64 FLAG=FLAG_E;
	int32_t bestScore=-2147483647;
	if(SEARCH_TIME!=0 && CHECK_TIME()){
		return 0xdeadbeef;
	};
	int32_t a,b;
	a=alpha;
	b=beta;
    for (u64 i = 0; i < moveCount; i++) {
		M=moveStack[ply][i];		
		board2=board1;
		u64 currCut=CUT_NODES;
		u64 totalSnapShot=NODES_SEARCHED;
		if(board2.MAKE_MOVE(M)){
			if(M==hashMOVE){
				HASH_MOVES_MADE+=1;
			};
			int32_t newDelta=board2.materialDiff();
			drawHash[drawPly]=board2.POSITION_ID;
			bool Mcapture= MOVE_CAP(M) != 0;
			if(isDrawRepetition(board2.POSITION_ID,drawHash,drawPly)){
				score=0;
			};
			//score = -negaScout(board2,moveStack, -(a-1), -a,-color,LMRd-1,seldepth,ply+1,false,drawHash,drawPly+1,Mcapture);
			if( (legalMoves > 0) && depth>=3 && ply > 2){
				u64 LMRd=depth-3;
				score = -negaScout(board2,moveStack, -beta, -alpha,-color,LMRd,seldepth,ply+1,drawHash,drawPly+1,Mcapture);
				if(score>alpha){
					score=-negaScout(board2,moveStack, -beta, -alpha,-color,depth-1,seldepth,ply+1,drawHash,drawPly+1,Mcapture);
				};
			}else{
				score = -negaScout(board2,moveStack, -beta, -alpha,-color,depth-1,seldepth,ply+1,drawHash,drawPly+1,Mcapture);
			};
			a=max(a,score);
			if(score>bestScore){bestScore=score; bM=M;};
			drawHash[drawPly]=0;
			legalMoves++;
			if (score>=alpha){
				FLAG=FLAG_A;
				alpha=bestScore;
				if(MOVE_CAP(M)==0 && score<beta){
					HISTORY_ARRAY[board1.whoPlays][board1.pieceBoard[MOVE_START(M)]][MOVE_DES(M)]+=depth*depth;
				};
				PV_TABLE[ply][ply]=M;
				for (int next_ply = ply + 1; next_ply < PV_LENGTH[ply + 1]; next_ply++){
					PV_TABLE[ply][next_ply] = PV_TABLE[ply + 1][next_ply];
				}
				// adjust PV length
				PV_LENGTH[ply]=PV_LENGTH[ply+1];
				if (a >= beta){
					if (MOVE_CAP(M)==0){
						KILLER_ADD(M,ply);
					};
					CUT_NODES+=1;
					FLAG=FLAG_B;
					break;
				};
			};
			b=a+1;
		};
    };
	/* Transposition Entry*/
	if (entry->depth < (depth) && (entry->visits < 15 && entry->depth < depth-5)){ /* If entry depth < depth overwrite tune in future*/
		entry->key=key;
		entry->bestmove=bM;
		entry->score=bestScore;
		entry->flag=FLAG;
		entry->depth=depth;
		entry->visits=1;
	};
    if(legalMoves==0){
		if(board1.isCheck_m()!=0){
			return -(500000-ply);
		}else{
			return 0;
		};
	};
	return bestScore;
}
u64 perft(Board board1,u64 depth,u64 ply,u64 (&moveStack)[50][218]){
	if (depth==0){
		//board1.printPieceBoard();
		return 1;
	};
	u64 x=0ull;
	u64 M=0ull;
	u64 moveCount=board1.GENERATE_MOVES(moveStack[ply]);
	Board board2;
	for(int i=0;i<moveCount;i++){
		board2=board1;
		M=moveStack[ply][i];
		if(board2.MAKE_MOVE(M)){
			u64 IDtest=board2.setPositionID();
			if(IDtest!=board2.POSITION_ID){
				cout<<"ID ERROR: 0x"<<std::hex<<IDtest<<" != 0x"<<board2.POSITION_ID<<std::dec<<" AT PLY "<<ply<<
				" Mc "<<MOVE_CAP(M)<<" Mp "<<MOVE_PROMOTION(M)<<" Mep "<<MOVE_ENPASSANT(M)<<" PIECE MOVED: "<<(int)board1.pieceBoard[MOVE_START(M)]<<"\n";
				board1.printPieceBoard();
				board2.printPieceBoard();
			};
			u64 sep=perft(board2,depth-1,ply+1,moveStack);
			x+=sep;
			/*
			if (ply==0){
				cout<<squarestr[MOVE_START(M)]<<squarestr[MOVE_DES(M)]<<piecePrints[MOVE_PROMOTION(M)]<<" "<<sep<<"\n";
			};
			*/
		}
	}
	return x;
};
inline void printPV(int32_t eval,u64 depth,u64 seldepth){
	u64 PV_TEST=0;
	cout<<"info depth "<<depth<<" seldepth "<<seldepth<<" nodes "<<NODES_SEARCHED<<" cutnodes "<<CUT_NODES<<" qnodes "<<QNODES_SEARCHED<<" hashhits "<<HASH_HITS<<" hashmoves "<<HASH_MOVES_MADE<<" score cp "<<eval;
	if(SEARCH_TIME!=0){
		cout<<" time "<<TIME_USED();
	};
	cout<<" pv ";
	while (PV_TEST<PV_LENGTH[0]){
		cout<<squarestr[MOVE_START(PV_TABLE[0][PV_TEST])]<<squarestr[MOVE_DES(PV_TABLE[0][PV_TEST])]<<piecePrints[MOVE_PROMOTION(PV_TABLE[0][PV_TEST])];
		if(MOVE_PROMOTION(PV_TABLE[0][PV_TEST])!=0){cout<<" ";};
		PV_TEST++;
	};
	cout<<"\n";
};
inline u64 iterativeDeepening(Board board,u64 depth,u64 (&drawHash)[218],u64 drawPly){
	u64 MOVEGENTEST[MAX_DEPTH][218];
	for(int i=0; i<TABLE_SIZE;i++){
		hash_table[i]={0,0,0,0,0,0};
	};
	int32_t boardColor;
	if(board.whoPlays){
		boardColor=1;
		SEARCH_TIME=wtime/10;
	}else{
		boardColor=-1;
		SEARCH_TIME=btime/10;
	};
	u64 seldepth=1;
	int32_t startingEval=board.Evaluation(0,0,0,boardColor)*boardColor; 
	u64 bestmove=0;
	int32_t alphaW= startingEval-50;
	int32_t betaW=   startingEval+50;
	for(int z=1;z<=depth;z+=1){
		if((z%5==0)&&z<30){
			RESET_HISTORY();
			for(int i=0; i<TABLE_SIZE;i++){
				hash_table[i]={0,0,0,0,0,0};
			};
			seldepth++;
		};
		NODES_SEARCHED=0;
		CUT_NODES=0;
		QNODES_SEARCHED=0;
		HASH_HITS=0;
		HASH_MOVES_MADE=0;
		int32_t eval=negaScout(board,MOVEGENTEST,alphaW,betaW,boardColor,z,(z-1)+seldepth,0,drawHash,drawPly);
		if(PV_LENGTH[0]<z){
			NODES_SEARCHED=0;
			CUT_NODES=0;
			QNODES_SEARCHED=0;
			HASH_HITS=0;
			HASH_MOVES_MADE=0;
			eval=negaScout(board,MOVEGENTEST,-2147483647,2147483647,boardColor,z,(z-1)+seldepth,0,drawHash,drawPly);
		};
		if(SEARCH_TIME!=0 && (CHECK_TIME())){
			break;
		};
		alphaW= eval-50;
		betaW=  eval+25;
		bestmove=PV_TABLE[0][0];
		printPV(eval,z,seldepth);
	};
	return bestmove;
};
u64 parsePosition(char*command,Board* board,u64 (&drawHash)[218]){
	//Following Maksim Korzh's tutorial
	/*EXAMPLE COMMAND 
		string uciMove="e2e4";
		board->UCI_MOVE(uciMove);
	*/
	RESET_HISTORY();
	board->init_Board();
	char* currCommand=command+9; //increment string pointer
	if (strncmp(currCommand,"startpos",8)==0){
		board->init_Board();
		currCommand+=9;
	}
	else{
		//printf("parsing\n");
		currCommand+=4;
	};
	if (strncmp(currCommand,"moves",5)==0){
		//printf("parsing\n");
		currCommand+=6;
		
	};
	//parse moves 
	//moves available
	currCommand=strstr(command,"moves");
	u64 count=0;
	if(currCommand!=NULL){
		//printf("MOVES PARSE %s\n",currCommand);
		while(true){
			char* moveString=strstr(currCommand," ");
			currCommand+=(moveString-currCommand);// Adjust pointer by difference
			drawHash[count]=board->POSITION_ID;
			if (moveString==NULL){
				break;
			};
			//printf("%s\n",moveString);
			int test=board->UCI_MOVE(moveString);
			currCommand+=4;
			count+=1;
		}
		
	};
	//printf("%s\n",command);
	return count;
};
void self_play(){

};
void UCI_LOOP(){
	init_Zobrist();
	Board board;
	//FOLLOWING CODE INSPIRED BY: Maksim Korzh
	
	//reset STDIN & STDOUT buffers
	setbuf(stdin,NULL);
	setbuf(stdout,NULL);
	//define a user / GUI input buffers
	char userInput[9000];
	//print engine input
	printf("id name AnachoviiC\nid author Jackson S\nuciok\n");
		//< id name AnachoviiC
		//< id Author Jackson S
		//< uciok
	//main loop
	while(true){
		u64 drawHash[218];
		u64 drawPly=0;
		memset(userInput,0,sizeof(userInput));
		//output must reach GUI
		fflush(stdout);
		//get GUI input
		if(!fgets(userInput,9000,stdin)){
			continue;
		};
		//input must be available
		if(userInput[0]=='\n'){
			continue;
		};
		//parse UCI "isready"
		if (strncmp(userInput,"isready",7)==0){
			printf("readyok\n");
			continue;
		};
		//parse UCI position
		if (strncmp(userInput,"position",8)==0){
			//proccess position command
			//parse position
			drawPly=parsePosition(userInput,&board,drawHash);
			//printBB(board.bitboards[0][4]);
			continue;
		};
		if (strncmp(userInput,"ucinewgame",10)==0){
			board.init_Board();
			continue;
		};
		if (strncmp(userInput,"go",2)==0){			
			u64 goDepth=15;
			SEARCH_START_TIME=0;
			if(strncmp(userInput,"go depth",8)==0){
				goDepth=atoi(strstr(userInput+3," "));
				SEARCH_START_TIME=0;
			};
			if(strncmp(userInput,"go wtime",8)==0){
				auto time = std::chrono::system_clock::now(); // get the current time
				auto since_epoch = time.time_since_epoch(); // get the duration since epoch
				auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(since_epoch);
				SEARCH_START_TIME = millis.count(); // just like java (new Date()).getTime();
				wtime=atoi(strstr(userInput+3," "));
				btime=atoi(strstr(strstr(userInput,"btime")," "));
				goDepth=MAX_DEPTH;
			}else if(strncmp(userInput,"go movetime",11)==0){
				auto time = std::chrono::system_clock::now(); // get the current time
				auto since_epoch = time.time_since_epoch(); // get the duration since epoch
				auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(since_epoch);
				SEARCH_START_TIME = millis.count(); // just like java (new Date()).getTime();
				wtime=atoi(strstr(userInput+3," "));
				btime=wtime;
				goDepth=MAX_DEPTH;
			}else{
				wtime=0;
				btime=0;
				SEARCH_START_TIME=0;
			};
			u64 bestmove=iterativeDeepening(board,goDepth,drawHash,drawPly);
			cout<<"bestmove "<<squarestr[MOVE_START(bestmove)]<<squarestr[MOVE_DES(bestmove)]<<piecePrints[MOVE_PROMOTION(bestmove)];
			cout<<"\n";
			continue;
		};
		if (strncmp(userInput,"quit",4)==0){
			break;
		};
		if (strncmp(userInput,"uci",3)==0){
			printf("id name AnachoviiC\nid author Jackson S\nuciok\n");
			continue;
		};
		if(strncmp(userInput,"d",1)==0){board.printPieceBoard();};
		if(strncmp(userInput,"dtest",5)==0){
			u64 dtestMOVE[218];
			u64 moveCount=board.GENERATE_MOVES(dtestMOVE);
			board.sortMoves(moveCount,dtestMOVE,0,0);
			u64 MOVEGENTEST[MAX_DEPTH][218];
			int32_t color = -1;
			if(board.whoPlays){
				color=1;
			};
			printf("Qvalue: %i \n",QSearch(board,MOVEGENTEST, -500000, 500000,color,MAX_DEPTH,0));
			printMOVEValues(dtestMOVE,moveCount);
			printBB(board.getAttacks());
			/*
			printf("BLACK PIECES \n");
			for(int i=1;i<7;i++){
				printBB(board.bitboards[0][i]);
			};
			printf("WHITE PIECES \n");
			for(int i=1;i<7;i++){
				printBB(board.bitboards[1][i]);
			};
			*/
		};
		if(strncmp(userInput,"perft",5)==0){
			u64 dtestMOVE[50][218];
			u64 NODES=perft(board,6,0,dtestMOVE);
			printf("NODES COUNTED: %lu\n",NODES);
		};
	};
};
int main(){
	UCI_LOOP();
	/*
		#############################################
		#  TO DO:     Improvement Goals             #
		#############################################
			NULL MOVE CREATING PV ERRORS
				-Proposed fix; add bool to keep track of when in "Null" search
				((02/16/25)Op(00/00/00)Cl

			Illegal moves from UCI_MOVE func 
				-Fix illegal moves made when the engine is black.
				(01/16/25)Op(00/00/00)Cl
					-ILLEGAL MOVE ON KINGSIDE CASTLING
			Better Move Ordering
				-Main goal:
					Improve play by removing cumbersome move oredering
					in favour of value based system for all types of moves
						-Side quest:
							Increase accuracy of statistical move orders.
							Goal of 15% correct first move pick
						
				(01/16/25)Op(00/00/00)Cl
			ZobristHashing
				-Main goal(s):
					Make zobrist hash match that created via method
						position startpos moves e2e4 e7e5 g1f3 g8f6 f1c4 f8c5
					Draw detection
				(01/16/25)Op(02/01/25)Cl
			IMPROVE ENDGAME PLAY
			
			KING SAFETY
		
			PSVT-TUNING
				-Mobility scores currently trump piece development.
				
		USEFUL INFO
			square= square ^ 0b111000 	Mirrors the square across the board
			
			file= square & 7           2 operations
			rank= (square >> 3) & 7    3 operations
			
		~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~			
		##########################################

	TEST POSITIONS

		DEBUG    <UciProtocol (pid=8192)>: << position startpos moves e2e4 g7g5 g1f3                                                            engine.py:950
		DEBUG    <UciProtocol (pid=8192)>: << go wtime 181780 btime 177999 winc 2000 binc 2000

		>AnachoviiC(1): position startpos moves e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g1f3 e7e6 f1e2 g8e7 c1g5
		>AnachoviiC(1): isready
		<AnachoviiC(1): readyok
		>AnachoviiC(1): go wtime 391186 btime 420000
		
		position startpos moves g1f3 c7c5 g2g3 g7g6 f1g2 f8g7 b1c3 d7d6 a2a3 d8a5 e1g1 b8c6 b2b3 g7c3 d2c3 a5c3 a1a2 c3a5 c2c4 a5c7 e2e4 g8f6
		>AnachoviiC(6): isready
		<AnachoviiC(6): readyok
		>AnachoviiC(6): go wtime 143542 btime 165201 winc 15000 binc 15000 movestogo 29
		
		>AnachoviiC(9): position startpos moves d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 a2a3 b4c3 b2c3 e8g8 g1f3 b8c6 d1c2 d7d5 e2e3 d5c4 f1c4
		>AnachoviiC(9): isready
		<AnachoviiC(9): readyok
		>AnachoviiC(9): go wtime 158234 btime 141126 winc 15000 binc 15000 movestogo 32
		
		position startpos moves d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 e2e3 b8d7 c4c5
		
		position startpos moves g1f3 g8f6 c2c4 b7b6 g2g3 c7c5 d2d3 b8c6 b1c3 c8b7 e2e4 e7e5 h2h4 a7a6 c3d5 h7h6 f1h3 f8d6 d5f6 g7f6 c1d2 h6h5 e1e2 e8g8 g3g4 h5g4 h3g4
		go wtime 2426 btime 2546 winc 300 binc 300 movestogo 27
		
		position startpos moves c2c4 c7c5 g1f3 g8f6 b1c3 d7d5 d1a4 c8d7 a4b3 d5d4 c3b5 b8c6 h2h4 d8a5 a2a4 d7f5 b5d6 e7d6 e2e3 c6b4 e1e2 d4d3 e2e1 b4c2 e1d1 c2a1 b3d3 f5d3 f1d3 a5a4 d1e1 a1b3 e1e2 a4a1 f3d4 c5d4 h1h3 b3c1 e2e1 c1d3 e1e2 d3b2 f2f3 a1d1 e2f2 d1d2 f2g3 f6h5 g3h2 d4e3 h2g1 e3e2 f3f4 e2e1q g1h2 d2f4 g2g3 b2c4 g3f4 e1f2 h2h1 f2f1 h1h2 f1f2 h2h1 f2f1 h1h2 f1h3 h2h3 h5f4 h3h2 d6d5 h2h1 f8e7 h4h5 f4h5 h1g2 h5f4 g2h2 e7d6 h2g1 e8d7 g1h1 d5d4 h1h2 d4d3 h2h1 d3d2 h1g1 d2d1q g1h2 f4d3 h2g2 d1e2 g2g1 d6c5 g1h1 c5d6 h1g1 d6c5 g1h1 e2e4 h1h2 c5d6 h2g1 h7h5 g1f1 g7g5 f1g1 e4e1 g1g2 c4d2 g2h3 d3f4 h3h2 e1d1 h2g3 d1h1 g3f2 d6c5 f2g3 c5d6 g3f2 d6c5 f2g3 h5h4 g3g4 h1g1 g4f5 c5e7 f5e5 g1a1 e5f5 a1b1 f5g4 b1g1 g4f5 g1b1 f5g4 b1d1 g4f5 a7a5 f5e5 d1g1 e5f5 h4h3 f5e5 f7f6 e5f5 g1c5 f5g4 f6f5 g4g3 d2f1 g3f3 f1d2 f3g3 d2f1 g3f3 g5g4 f3f4 f1d2 f4g3 d2f1 g3f4 f1d2 f4g3 c5e5 g3f2 b7b5 f2g1 e5e1 g1h2 e1g1 h2g1 g4g3 g1h1 d2f1 h1g1 f1d2 g1h1 d2f1 h1g1 h3h2 g1f1 h2h1q f1e2 h1e4 e2d2 h8h1 d2c3 e7b4 c3b2 e4e2 b2b3 e2e4 b3b2 e4e2 b2b3 a5a4 b3b4 g3g2 b4c5 e2e4 c5b6 a8b8 b6a5 b8a8 a5b6 a8b8 b6a5 g2g1q a5a6 b8a8 a6b5 a8g8 b5a5 g8a8 a5b5 a8g8 b5a5 f5f4 a5a6 f4f3 a6a5 a4a3 a5a6 e4e2 a6a5 g8a8 a5b4 e2e4 b4b3 e4e3 b3c4 e3e4 c4c3 e4e3 c3c4 e3e4 c4c3 e4b4 c3b4 h1h5 b4c3 a8b8 c3d3 f3f2 d3d2 h5h1 d2d3 h1h5 d3d2 f2f1q d2c2 g1g6 c2d2 g6f5 d2e3 f1e1 e3d4 a3a2 d4c4 f5f1 c4d4 e1f2 d4c3 f1e1 c3d3 e1f1 d3c3 f1e1 c3d3 a2a1q d3c4 h5h4 c4d3 f2c2 d3c2 b8b2 c2d3 e1f1 d3e3 b2e2 e3d3 e2b2 d3e3 b2e2 e3d3 a1b1 d3c3 h4h3 c3d4 f1g1 d4c4 e2c2 c4d5 c2e2 d5c4 e2c2 c4d5 h3h1 d5e5 c2e2 e5f4 b1a1 f4f3 h1h2 f3f4 h2h1 f4f3 h1h2 f3f4 e2f2 f4e4 g1h1 e4e3 h2g2 e3d3 a1d4 d3d4 f2f4 d4d5 h1g1 d5e5 g1a1 e5f4 g2g1 f4e3 g1h1 e3f3 a1g1 f3e4 g1e1 e4d3 e1a1 d3e3 h1h5 e3f2 h5h2 f2f3 h2g2 f3g2 a1e1 g2h2 e1e4 h2g1 e4e1 g1h2 e1e4 h2g1 e4g4 g1f1 g4g5 f1e1 g5f4 e1d1 f4g3 d1d2 g3g1
		go wtime 9151 btime 6860 winc 300 binc 300 movestogo 20
		
		position startpos moves e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 f1d3 a7a5 c2c3 g8f6 c1f4 b8d7 d1a4 f6g4 h2h3 g4f2 e1f2 e7e6 g1f3 f8e7 b1d2 g7g5 f4g3 h7h6 h3h4 g5h4 g3h4 e7h4 h1h4 h6h5 a1h1 e8g8 h4h5
	
		position startpos moves g1f3 g8f6 c2c4 b7b6 d2d4 e7e6 a2a4 f6e4 b1c3 f8b4 c1d2 e4d2 d1d2 c8b7 f3e5 d8h4 d2e3 b8c6 a1d1 h4h5 g2g4 h5h4 d4d5 b4c5 e5g6 h7g6 e3f3 c6e5 f3g3 h4g3 f2g3 e5g4 h2h3 g4f2 b2b4 f2d1 e1d1 c5b4 c3a2 b4d6 a2c3 d6g3 c3e4 g3e5 f1g2 e6d5 c4d5 h8h4 e4f2 h4a4 g2f3 a4a2 f2g4 e5f4 d1e1 f7f5 e2e3 f5g4 h3g4 f4e3 h1h8 e8f7 h8a8 b7a8 f3d1 a8d5 d1b3 d5b3 e1f1 b3c4 f1e1 c4d5 e1d1 d5c4 g4g5 c4e2 d1e1 e2c4 e1d1 c4e2 d1e1 e2f3 e1f1 f3g2 f1e1 g2d5 e1d1 d5b3 d1e1 e3g5 e1f1 b3c4 f1g1 g5e3 g1h1 e3g5 h1g1 g5e3 g1h1 e3f4 h1g1 f7e7 g1h1 c4d5 h1g1 d5c4 g1h1 c4d5 h1g1 a7a5 g1f1 f4e3 f1e1 d5g2 e1d1 g2f3 d1e1 f3g2 e1d1 g2f3 d1e1 a2d2 e1f1 c7c5 f1e1 c5c4 e1f1 d2f2 f1g1 f2b2 g1f1 f3g2 f1e1 g2f3 e1f1 f3g2 f1e1 g6g5 e1d1 g2f3 d1e1 e3f2 e1f1 f2e3 f1e1 e3f2 e1f1 f2g1 f1g1 d7d5 g1f1 a5a4 f1g1 f3e2 g1h2 b2b1 h2g3 b6b5 g3h2 e2f3 h2h3 c4c3 h3h2 d5d4 h2h3 f3e2 h3h2 e2d1 h2g2 b1b2 g2f1 d1f3 f1g1 f3g2 g1h2 g2f3 h2g1 f3g2 g1h2 a4a3 h2g3 g2f3 g3f3 b2b1 f3g4 b1c1 g4g5 c3c2 g5g6 c1g1 g6f5 g1e1 f5g6 e1h1 g6f5 c2c1q f5e4 c1e3 e4d5 h1h5 d5c6 a3a2 c6b6 d4d3 b6b7 a2a1q b7c7 e3a7 c7c6 a7c7 c6c7 b5b4 c7b8 g7g6 b8b7 h5b5 b7c6 b5h5 c6b6 a1a4 b6c7 a4a1 c7b7 h5b5 b7c6 a1a4 c6c7 b4b3 c7c6 b5h5 c6c7 h5b5 c7c6 b5h5 c6c7 d3d2 c7b7 a4b5 b7a8 h5c5 a8a7 c5h5 a7a8 h5c5 a8a7 d2d1q a7a8 b5a4 a8b8 a4c4 b8a7 g6g5 a7b7 c5b5 b7a6 b5c5 a6a7 c5a5 a7b7 a5b5 b7a6 b3b2 a6a7 b5a5 a7b6 b2b1q b6a5 b1a1 a5b6 a1b1 b6a5 b1a1 a5b6 g5g4 b6b7 a1b1 b7a7 c4c3 a7a6 d1d6 a6a7 d6d5 a7a6 c3c2 a6a7 b1a1 a7b6 a1a6 b6a6 g4g3 a6b6 c2c7 b6c7 d5c5 c7b7 c5c2 b7a6 g3g2 a6b5 g2g1q b5a6 c2c4 a6b7 c4b4 b7c6 b4c4 c6b7 c4b4 b7c6 g1b1 c6d5 b4a4 d5e5 b1h1 e5f5 a4b5 f5f4 h1g1 f4f3 b5a5 f3e2 g1h1 e2e3 a5a3 e3d2 h1g1 d2e2 a3a2 e2d3 g1b1 d3e3 b1c1 e3f3 c1h1 f3e3 a2a3 e3d2 h1g1 d2e2 a3a2 e2d3 g1b1 d3e3 b1c1 e3f3 
		
		position startpos moves e2e4 e7e5 g1f3 d7d5 e4d5 f8d6 f1b5 e8f8 e1g1 e5e4 f3e1 g8f6 c2c4 f6g4 b1c3 d6h2
		
		position startpos moves g1h3 b8c6 h3g1 d7d5 g1h3 c8g4 h3g1 d8d7 g1h3 a7a6 h3g1 a8a7 g1h3
		
		CHECKMATE:
			position startpos moves g1f3 g8f6 c2c4 b7b6 d2d4 e7e6 a2a4 f6e4 b1c3 f8b4 c1d2 e4d2 d1d2 c8b7 f3e5 d8h4 d2e3 b8c6 a1d1 h4h5 g2g4 h5h4 d4d5 b4c5 e5g6 h7g6 e3f3 c6e5 f3g3 h4g3 f2g3 e5g4 h2h3 g4f2 b2b4 f2d1 e1d1 c5b4 c3a2 b4d6 a2c3 d6g3 c3e4 g3e5 f1g2 e6d5 c4d5 h8h4 e4f2 h4a4 g2f3 a4a2 f2g4 e5f4 d1e1 f7f5 e2e3 f5g4 h3g4 f4e3 h1h8 e8f7 h8a8 b7a8 f3d1 a8d5 d1b3 d5b3 e1f1 b3c4 f1e1 c4d5 e1d1 d5c4 g4g5 c4e2 d1e1 e2c4 e1d1 c4e2 d1e1 e2f3 e1f1 f3g2 f1e1 g2d5 e1d1 d5b3 d1e1 e3g5 e1f1 b3c4 f1g1 g5e3 g1h1 e3g5 h1g1 g5e3 g1h1 e3f4 h1g1 f7e7 g1h1 c4d5 h1g1 d5c4 g1h1 c4d5 h1g1 a7a5 g1f1 f4e3 f1e1 d5g2 e1d1 g2f3 d1e1 f3g2 e1d1 g2f3 d1e1 a2d2 e1f1 c7c5 f1e1 c5c4 e1f1 d2f2 f1g1 f2b2 g1f1 f3g2 f1e1 g2f3 e1f1 f3g2 f1e1 g6g5 e1d1 g2f3 d1e1 e3f2 e1f1 f2e3 f1e1 e3f2 e1f1 f2g1 f1g1 d7d5 g1f1 a5a4 f1g1 f3e2 g1h2 b2b1 h2g3 b6b5 g3h2 e2f3 h2h3 c4c3 h3h2 d5d4 h2h3 f3e2 h3h2 e2d1 h2g2 b1b2 g2f1 d1f3 f1g1 f3g2 g1h2 g2f3 h2g1 f3g2 g1h2 a4a3 h2g3 g2f3 g3f3 b2b1 f3g4 b1c1 g4g5 c3c2 g5g6 c1g1 g6f5 g1e1 f5g6 e1h1 g6f5 c2c1q f5e4 c1e3 e4d5 h1h5 d5c6 a3a2 c6b6 d4d3 b6b7 a2a1q b7c7 e3a7 c7c6 a7c7 c6c7 b5b4 c7b8 g7g6 b8b7 h5b5 b7c6 b5h5 c6b6 a1a4 b6c7 a4a1 c7b7 h5b5 b7c6 a1a4 c6c7 b4b3 c7c6 b5h5 c6c7 h5b5 c7c6 b5h5 c6c7 d3d2 c7b7 a4b5 b7a8 h5c5 a8a7 c5h5 a7a8 h5c5 a8a7 d2d1q a7a8 b5a4 a8b8 a4c4 b8a7 g6g5 a7b7 c5b5 b7a6 b5c5 a6a7 c5a5 a7b7 a5b5 b7a6 b3b2 a6a7 b5a5 a7b6 b2b1q b6a5 b1a1 a5b6 a1b1 b6a5 b1a1 a5b6 g5g4 b6b7 a1b1 b7a7 c4c3 a7a6 d1d6 a6a7 d6d5 a7a6 c3c2 a6a7 b1a1 a7b6 a1a6 b6a6 g4g3 a6b6 c2c7 b6c7 d5c5 c7b7 c5c2 b7a6 g3g2 a6b5 g2g1q b5a6 c2c4 a6b7 c4b4 b7c6 b4c4 c6b7 c4b4 b7c6 g1b1 c6d5 b4a4 d5e5 b1h1 e5f5 a4b5 f5f4 h1g1 f4f3 b5a5 f3e2 g1h1 e2e3 a5a3 e3d2 h1g1 d2e2 a3a2 e2d3 g1b1 d3e3 b1c1 e3f3 c1h1 f3e3 a2a3 e3d2 h1g1 d2e2 a3a2 e2d3 g1b1 d3e3
		
		BAD MOVES:
			position startpos moves b1c3 d7d5 d2d4 g8f6 g1f3 c7c5 d4c5 b8c6 c1g5 d5d4
			
			position startpos moves e2e4 b8c6 b1c3 b7b6 d2d4 c8b7 g1f3 h7h6 d4d5 c6b8 f1c4 g7g5 d1d4 g8f6 e4e5 c7c5 d4d3 f6h5 g2g4 h5f4 c1f4 g5f4 e1g1 f8g7 a1d1 e8g8 f1e1 a7a6 a2a4 d8e8 h2h3
		
			                 d2d4 d7d5 e2e4 b8d7 e4d5 h7h6 f1d3 d7f6 f2f4 d8d5 g1f3 d5e6 d1e2 e6a2 a1a2 f6d7 f3e5 d7e5 e2e5
                             c8e6 b1c3 e6d7 e5c7 g7g5 e1d2 d7c6 a2a5 g5f4 c3b5 a8d8 a5a7 e7e6 d4d5
                             f8b4 d2e2 b4c5 c1f4 c5a7 d5c6 a7b8 b5d6 d8d6 c7b8 d6d8 b8b7 g8e7 e2d2
                             e7d5 f4d6 d8d6 h2h3 e8g8 h1c1 d5f4 c6c7 d6d7 b7b4 d7c7 b4f4 f7f5 f4c7
                             h6h5 d2c3 f8f7 c7b8 f7f8 b8b4 f8c8 c3b3 c8d8 b3a2 d8a8 a2b3 a8f8 b4a5
                             f8b8 b3c3 b8c8 c3b3 c8b8 b3c3 b8c8 c3d2 g8f7 a5a7 f7f8 a7a5 f8g7 a5a7
                             g7f8 a7a5 f8g7 a5b4 g7h8 c2c4 e6e5 d2e3 c8d8 c4c5 f5f4 e3e4 d8d4 b4d4
                             e5d4 d3a6 d4d3 c1h1 d3d2 h1d1 f4f3 g2g3 f3f2 a6f1 h5h4 g3g4 h8g7 e4d3
                             g7g6 b2b4 g6f7 b4b5 f7f6 d3c2 f6e5 c2d3 e5f6 d3c2 f6e5 c2c3 e5f4 c3d3
                             f4g5 d3c3 g5f4 c3d3 f4g5 d3c4 g5f6 c4b4 f6g5 b4a4 g5f4 c5c6 f4e4 c6c7
                             e4f3 a4a3 f3e3 a3a4 e3f4 b5b6 f4g3 b6b7 g3f3 g4g5 f3e3 g5g6 e3f4 f1a6
                             f2f1q a6f1 f4e5 d1a1 d2d1r a1d1 e5f6 f1a6 f6g7 a4a3 g7f6 a3a4 f6g7 a4a3
                             g7f6 a3b4 f6g7 b4a4 g7f6 a4b4 f6g7 b4a4 g7f6 a6f1 f6g7 f1b5 g7g6 b5a6
                             g6g5 a4a3 g5f4 a3b2 f4g3 b2c3 g3g2 d1f1 g2h3 f1d1 h3g3 c3b2 g3f3 d1f1
                             f3g2 a6b5 g2g3 b5a6 g3h2 f1c1 h4h3 c1f1 h2g2 f1c1 h3h2 a6b5 h2h1r c1c2
                             g2g3 c2c3 g3f4 c3c4 f4e5 c4c2 h1h8 b2b1 e5f6 c2c1 f6e5 b5d7 h8h1 c1h1
                             e5f4 h1d1 f4e3 b1a2 e3e2 d7h3 e2f2 d1c1 f2g3 h3d7 g3f2 d7b5 f2g3 b5a6
                             g3f3 a6b5 f3g3 b5a6 g3f3 c1b1 f3e4 b1d1 e4f3 d1c1 f3f4 c1b1 f4e5 b1d1
                             e5f4 d1b1 f4e5 b1d1 e5f4 d1f1 f4g3 f1b1 g3f2 a6f1 f2f3 f1h3 f3e4 b1d1
                             e4f4 d1b1 f4g5 h3d7 g5f6 b1c1 f6e5 c1d1 e5f4 d1c1 f4g3 d7a4 g3f2 a4d7
                             f2g2 d7a4 g2f2 a4d7 f2g2 c1b1 g2g3 d7b5 g3f3 b5a6 f3g2 b1a1 g2h2 a1c1
                             h2g2 c1b1 g2g3 a2b2 g3h2 b2a2 h2g3 a2b2 g3h2 a6b5 h2g3 b2c3 g3f2 b1f1
                             f2g2 f1c1 g2f2 c1f1 f2g2 f1c1 g2f2 c3b2 f2g2 c1a1 g2f2 a1c1 f2g2 c1a1
                             g2f2 b2c3'
		*/
};

