#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/*
   Kullanıcı Hesaplı Reversi (Othello) Oyunu
   1. Öğrenci: Nisa Nur Kuru 
       Numara: 240101063 
   2. Öğrenci: Bengü Gökçe Yılmaz 
       Numara: 240101088 
*/

// --- Sabitler ve Tanımlamalar ---
#define EMPTY 0
#define BLACK 1
#define WHITE 2

typedef struct {
    char username[50];
    unsigned long pin_hash;
    int games_won;
    int games_lost;
} UserRecord;

typedef struct {
    int game_id;
    char username[50];
    int board[8][8];
    int current_turn;
    unsigned long checksum;
} GameState;

// --- Temel Güvenlik: djb2 Hash Algoritması ---
unsigned long djb2_hash(unsigned char *str, size_t len) {
    unsigned long hash = 5381;
    for (size_t i = 0; i < len; i++) {
        hash = ((hash << 5) + hash) + str[i];
    }
    return hash;
}

// Hile koruması için GameState checksum hesaplama
unsigned long calculate_state_checksum(GameState *state) {
    unsigned long original_check = state->checksum;
    state->checksum = 0; // Checksum hesaplanırken alan 0 kabul edilir
    unsigned long res = djb2_hash((unsigned char *)state, sizeof(GameState));
    state->checksum = original_check;
    return res;
}

// --- Oyun Mekanikleri ---
void initBoard(int board[8][8]) {
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            board[i][j] = EMPTY;
    board[3][3] = WHITE; board[3][4] = BLACK;
    board[4][3] = BLACK; board[4][4] = WHITE;
}

void printBoard(int board[8][8]) {
    printf("\n    1 2 3 4 5 6 7 8\n");
    printf("  -----------------\n");
    for (int i = 0; i < 8; i++) {
        printf("%c | ", 'A' + i);
        for (int j = 0; j < 8; j++) {
            if (board[i][j] == BLACK) printf("B ");
            else if (board[i][j] == WHITE) printf("W ");
            else printf(". ");
        }
        printf("\n");
    }
}

// Belirli bir yönde kaç taş çevrileceğini sayar
int countInDirection(int board[8][8], int r, int c, int dr, int dc, int player) {
    int opponent = (player == BLACK) ? WHITE : BLACK;
    int count = 0;
    int currR = r + dr;
    int currC = c + dc;

    while (currR >= 0 && currR < 8 && currC >= 0 && currC < 8 && board[currR][currC] == opponent) {
        currR += dr;
        currC += dc;
        count++;
    }

    if (count > 0 && currR >= 0 && currR < 8 && currC >= 0 && currC < 8 && board[currR][currC] == player) {
        return count;
    }
    return 0;
}

int totalFlips(int board[8][8], int r, int c, int player) {
    if (board[r][c] != EMPTY) return 0;
    int total = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            total += countInDirection(board, r, c, dr, dc, player);
        }
    }
    return total;
}

void makeMove(int board[8][8], int r, int c, int player) {
    board[r][c] = player;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int count = countInDirection(board, r, c, dr, dc, player);
            for (int i = 1; i <= count; i++) {
                board[r + dr * i][c + dc * i] = player;
            }
        }
    }
}

// --- Dosya ve Hesap İşlemleri ---
void registerUser() {
    UserRecord newUser;
    char pin[10];
    printf("Kullanici adi: "); scanf("%s", newUser.username);
    printf("4 haneli PIN: "); scanf("%s", pin);
    newUser.pin_hash = djb2_hash((unsigned char *)pin, strlen(pin));
    newUser.games_won = 0;
    newUser.games_lost = 0;

    FILE *f = fopen("accounts.dat", "ab");
    fwrite(&newUser, sizeof(UserRecord), 1, f);
    fclose(f);
    printf("Kayit basarili!\n");
}

int loginUser(UserRecord *user) {
    char name[50], pin[10];
    int attempts = 0;
    while (attempts < 3) {
        printf("Kullanici adi: "); scanf("%s", name);
        printf("PIN: "); scanf("%s", pin);
        unsigned long login_hash = djb2_hash((unsigned char *)pin, strlen(pin));

        FILE *f = fopen("accounts.dat", "rb");
        if (f) {
            UserRecord temp;
            while (fread(&temp, sizeof(UserRecord), 1, f)) {
                if (strcmp(temp.username, name) == 0 && temp.pin_hash == login_hash) {
                    *user = temp;
                    fclose(f);
                    return 1;
                }
            }
            fclose(f);
        }
        attempts++;
        printf("Hatali giris! Kalan hak: %d\n", 3 - attempts);
    }
    printf("3 kez hatali giris yapildi. Program kapatiliyor.\n");
    exit(0);
}

void saveGame(GameState *state) {
    state->checksum = calculate_state_checksum(state);
    FILE *f = fopen("saved_games.dat", "ab");
    fwrite(state, sizeof(GameState), 1, f);
    fclose(f);
    printf("Oyun kaydedildi (ID: %d)\n", state->game_id);
}

// --- Oyun Döngüsü ve AI ---
void play(UserRecord *user, GameState *state) {
    int canMovePlayer, canMoveAI;
    while (1) {
        printBoard(state->board);
        canMovePlayer = 0;
        for(int i=0; i<8; i++) for(int j=0; j<8; j++) if(totalFlips(state->board, i, j, BLACK) > 0) canMovePlayer = 1;

        if (canMovePlayer) {
            char input[10];
            printf("Hamle gir (Orn: D3) veya 'S' (Kaydet): ");
            scanf("%s", input);
            if (toupper(input[0]) == 'S') {
                saveGame(state);
                return;
            }
            int r = toupper(input[0]) - 'A';
            int c = input[1] - '1';
            if (totalFlips(state->board, r, c, BLACK) > 0) { 
                makeMove(state->board, r, c, BLACK);
            } else {
                printf("Gecersiz hamle!\n"); continue;
            }
        } else printf("Size hamle yok, sira bilgisayarda.\n");

        // Greedy AI (White)
        int bestR = -1, bestC = -1, maxF = 0;
        for(int i=0; i<8; i++) {
            for(int j=0; j<8; j++) {
                int f = totalFlips(state->board, i, j, WHITE);
                if (f > maxF) { maxF = f; bestR = i; bestC = j; }
            }
        }
        if (bestR != -1) {
            printf("Bilgisayar hamlesi: %c%d\n", 'A'+bestR, bestC+1);
            makeMove(state->board, bestR, bestC, WHITE);
        }

        // Oyun bitti mi kontrolü (Basitlestirilmiş)
        // ... (Her iki taraf hamle yapamazsa döngü kirilir)
    }
}

int main() {
    UserRecord current;
    int choice;
    while (1) {
        printf("\n1. Kayit\n2. Giris\n3. Cikis\nSecim: ");
        scanf("%d", &choice);
        if (choice == 1) registerUser();
        else if (choice == 2) {
            if (loginUser(&current)) {
                GameState gs;
                initBoard(gs.board);
                gs.game_id = time(NULL);
                strcpy(gs.username, current.username);
                play(&current, &gs);
            }
        } else break;
    }
    return 0;
}