#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef _WIN32
  #include <windows.h>
  #include <conio.h>
  #define SLEEP_MS(ms) Sleep(ms)
#else
  #include <unistd.h>
  #define SLEEP_MS(ms) usleep((ms)*1000)
#endif

#define MAX_USERS         200
#define MAX_EMAIL         64
#define MAX_PASS          40
#define MAX_SENT_LEN      512
#define MAX_ATTEMPTS      1000
#define MAX_SESSION_ATT   256

#define USERS_DB_FILE     "users.db"
#define RESULTS_FILE      "results.csv"

#define C_RESET  "\x1b[0m"
#define C_RED    "\x1b[31m"
#define C_GREEN  "\x1b[32m"
#define C_YELLOW "\x1b[33m"
#define C_CYAN   "\x1b[36m"
#define C_BOLD   "\x1b[1m"

typedef struct {
    char email[MAX_EMAIL];
    char password[MAX_PASS];
    double bestWPM;
    double bestAcc;
    int attempts;
} User;

typedef struct {
    double wpm;
    double acc;
    char mode[24];     
    char difficulty[16];
    double seconds;
} Attempt;

typedef struct {
    Attempt list[MAX_SESSION_ATT];
    int count;
} Session;

User users[MAX_USERS];
int userCount = 0;
int currentUserIndex = -1;
Session session = { .count = 0 };

static void clearStdinLine(void){
    int c;
    while((c = getchar()) != '\n' && c != EOF) { }
}

static void pauseEnter(void){
    printf("\n" C_CYAN "Press Enter to continue..." C_RESET);
    fflush(stdout);
    int c = getchar();
    (void)c;
}

static void countdown3(void){
    printf("\nStarting in ");
    for(int i=3;i>=1;i--){
        printf("%d... ", i); fflush(stdout);
        SLEEP_MS(1000);
    }
    printf("GO!\n");
}

static const char* rank_from_wpm(double wpm){
    if (wpm < 20) return "Slow Learner";
    else if (wpm < 40) return " Improving";
    else if (wpm < 60) return " Fast Typer";
    else return "Typing Master";
}

static void get_timestamp(char* buf, size_t n){
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    strftime(buf, n, "%Y-%m-%d %H:%M:%S", tm);
}

static void strtolower_inplace(char* s){
    for (; *s; ++s) *s = (char)tolower((unsigned char)*s);
}

static void trim_newline(char* s){
    size_t n = strlen(s);
    if(n>0 && s[n-1]=='\n') s[n-1]='\0';
}

static const char* SENT_EASY[] = {
    "Time is gold.",
    "Keep it simple.",
    "Practice makes perfect.",
    "Code and learn.",
    "Dream big, work hard."
};
static const char* SENT_MED[] = {
    "The quick brown fox jumps over the lazy dog.",
    "Never underestimate the power of a good book.",
    "Programming is thinking, not typing.",
    "The early bird catches the worm.",
    "It always seems impossible until it's done."
};
static const char* SENT_HARD[] = {
    "Innovation distinguishes between a leader and a follower.",
    "The future belongs to those who believe in the beauty of their dreams.",
    "Premature optimization is the root of all evil.",
    "Simplicity is the soul of efficiency and the friend of clarity.",
    "In theory, theory and practice are the same; in practice, they are not."
};


static void ensure_results_csv_header(void){
    FILE *f = fopen(RESULTS_FILE, "r");
    if (!f){
        f = fopen(RESULTS_FILE, "w");
        if (f){
            fprintf(f, "timestamp,email,mode,difficulty,wpm,accuracy,time_sec\n");
            fclose(f);
        }
    } else {
        fclose(f);
    }
}

static void load_users(void){
    userCount = 0;
    FILE *f = fopen(USERS_DB_FILE, "r");
    if (!f) return;
    char line[256];
    while(fgets(line, sizeof(line), f)){
        trim_newline(line);
        if(line[0]=='#' || strlen(line)<3) continue;
        User u = {0};

        char *tok = strtok(line, ",");
        if(!tok) continue; strncpy(u.email, tok, MAX_EMAIL-1);
        tok = strtok(NULL, ","); if(!tok) continue; strncpy(u.password, tok, MAX_PASS-1);
        tok = strtok(NULL, ","); if(!tok) continue; u.bestWPM = atof(tok);
        tok = strtok(NULL, ","); if(!tok) continue; u.bestAcc = atof(tok);
        tok = strtok(NULL, ","); if(!tok) continue; u.attempts = atoi(tok);
        if (userCount < MAX_USERS) users[userCount++] = u;
    }
    fclose(f);
}

static void save_users(void){
    FILE *f = fopen(USERS_DB_FILE, "w");
    if (!f) return;
    for(int i=0;i<userCount;i++){
        fprintf(f, "%s,%s,%.2f,%.2f,%d\n",
            users[i].email, users[i].password, users[i].bestWPM, users[i].bestAcc, users[i].attempts);
    }
    fclose(f);
}

static void append_result_csv(const char* email, const char* mode, const char* diff, double wpm, double acc, double secs){
    ensure_results_csv_header();
    FILE *f = fopen(RESULTS_FILE, "a");
    if (!f) return;
    char ts[64]; get_timestamp(ts, sizeof(ts));
    fprintf(f, "%s,%s,%s,%s,%.2f,%.2f,%.2f\n", ts, email, mode, diff?diff:"-", wpm, acc, secs);
    fclose(f);
}

static int find_user_index(const char* email){
    for(int i=0;i<userCount;i++){
        if (strcmp(users[i].email, email)==0) return i;
    }
    return -1;
}

static int register_user(void){
    if (userCount >= MAX_USERS) { printf("User limit reached.\n"); return -1; }
    char email[MAX_EMAIL], pass[MAX_PASS], pass2[MAX_PASS];

    printf("\n==== REGISTER ====\n");
    printf("Email    : "); if (scanf("%63s", email)!=1) return -1; clearStdinLine();
    printf("Password : "); if (scanf("%39s", pass)!=1) return -1; clearStdinLine();
    printf("Confirm  : "); if (scanf("%39s", pass2)!=1) return -1; clearStdinLine();

    if (strcmp(pass, pass2)!=0){ printf(C_RED "Passwords do not match.\n" C_RESET); return -1; }
    if (find_user_index(email) != -1){ printf(C_RED "Email already exists.\n" C_RESET); return -1; }

    User u = {0};
    strncpy(u.email, email, MAX_EMAIL-1);
    strncpy(u.password, pass, MAX_PASS-1);
    u.bestWPM = 0.0; u.bestAcc = 0.0; u.attempts = 0;

    users[userCount++] = u;
    save_users();
    printf(C_GREEN "Registration successful! You can now log in.\n" C_RESET);
    return 0;
}

static int login_user(void){
    char email[MAX_EMAIL], pass[MAX_PASS];
    printf("\n==== LOGIN ====\n");
    printf("Email    : "); if (scanf("%63s", email)!=1) return 0; clearStdinLine();
    printf("Password : "); if (scanf("%39s", pass)!=1) return 0; clearStdinLine();

    int idx = find_user_index(email);
    if (idx != -1 && strcmp(users[idx].password, pass)==0){
        currentUserIndex = idx;
        printf(C_GREEN "\n Login successful! Welcome, %s!\n" C_RESET, users[idx].email);
        return 1;
    }
    printf(C_RED "\n Login failed! Email or password incorrect.\n" C_RESET);
    return 0;
}


static void compare_and_feedback(const char* target, const char* input, int *pCorrect, int *pTargetLen, int *pInputLen){
    int correct = 0;
    int tl = (int)strlen(target);
    int il = (int)strlen(input);

    printf("\nFeedback:\nTarget:  ");
    for(int i=0;i<tl;i++) putchar(target[i]);
    printf("\nTyped :  ");

    int m = tl < il ? tl : il;
    for (int i=0;i<m;i++){
        if (target[i]==input[i]){
            printf(C_GREEN "%c" C_RESET, input[i]);
            correct++;
        } else {
            printf(C_RED "%c" C_RESET, input[i]);
        }
    }

    if (il > tl){
        for(int i=tl;i<il;i++) printf(C_RED "%c" C_RESET, input[i]);
    }
    printf("\n");

    *pCorrect = correct;
    *pTargetLen = tl;
    *pInputLen = il;
}

static void do_countdown_wait_enter(void){
    printf("\nPress Enter when you're ready to start...");
    fflush(stdout);
    getchar();
    countdown3();
}

static Attempt run_typing_attempt(const char* target, const char* mode, const char* diffLabel){
    char input[MAX_SENT_LEN];
    time_t start, end;

    do_countdown_wait_enter();

    printf("\nStart typing:\n");
    time(&start);
    if (!fgets(input, sizeof(input), stdin)) input[0]='\0';
    time(&end);

    trim_newline(input);

    double timeTaken = difftime(end, start);
    int correct=0, tlen=0, ilen=0;
    compare_and_feedback(target, input, &correct, &tlen, &ilen);

    double accuracy = tlen > 0 ? ((double)correct / (double)tlen) * 100.0 : 0.0;
    double wordsTyped = ilen / 5.0;
    double wpm = timeTaken > 0 ? (wordsTyped / timeTaken) * 60.0 : 0.0;

    printf("\n===================================\n");
    printf("Results:\n");
    printf("Time Taken: %.2f seconds\n", timeTaken);
    printf("Accuracy  : %.2f%%\n", accuracy);
    printf("WPM       : %.2f (%s)\n", wpm, rank_from_wpm(wpm));
    printf("===================================\n");

    Attempt A = {0};
    A.wpm = wpm; A.acc = accuracy; A.seconds = timeTaken;
    strncpy(A.mode, mode, sizeof(A.mode)-1);
    strncpy(A.difficulty, diffLabel?diffLabel:"-", sizeof(A.difficulty)-1);
    return A;
}

static void update_user_stats_with_attempt(const Attempt* A){
    if (currentUserIndex < 0) return;
    User* u = &users[currentUserIndex];
    if (A->wpm > u->bestWPM) u->bestWPM = A->wpm;
    if (A->acc > u->bestAcc) u->bestAcc = A->acc;
    u->attempts++;
    save_users();

    if (session.count < MAX_SESSION_ATT){
        session.list[session.count++] = *A;
    }

    append_result_csv(u->email, A->mode, A->difficulty, A->wpm, A->acc, A->seconds);
}

static const char* pick_sentence(const char* diffLabel){
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)rand();
    srand(seed);
    if (strcmp(diffLabel,"Easy")==0){
        int n = (int)(sizeof(SENT_EASY)/sizeof(SENT_EASY[0]));
        return SENT_EASY[rand()%n];
    } else if (strcmp(diffLabel,"Medium")==0){
        int n = (int)(sizeof(SENT_MED)/sizeof(SENT_MED[0]));
        return SENT_MED[rand()%n];
    } else {
        int n = (int)(sizeof(SENT_HARD)/sizeof(SENT_HARD[0]));
        return SENT_HARD[rand()%n];
    }
}

static void mode_default(void){
    int choice=0;
    while(1){
        printf("\nChoose Difficulty:\n");
        printf("1. Easy\n2. Medium\n3. Hard\nChoice: ");
        if (scanf("%d", &choice)!=1){ clearStdinLine(); continue; }
        clearStdinLine();
        if (choice>=1 && choice<=3) break;
        printf("Invalid.\n");
    }
    const char* diff = (choice==1) ? "Easy" : (choice==2 ? "Medium":"Hard");
    const char* target = pick_sentence(diff);

    printf("\nTyping Tester Game\n");
    printf("===================================\n");
    printf("Type the following sentence:\n\n");
    printf(C_BOLD "\"%s\"" C_RESET "\n", target);

    Attempt A = run_typing_attempt(target, "Default", diff);
    update_user_stats_with_attempt(&A);

    char again='n';
    printf("\nPlay again with a new sentence? (y/n): ");
    if (scanf(" %c", &again)!=1) { clearStdinLine(); return; }
    clearStdinLine();
    if (again=='y' || again=='Y') mode_default();
}

static void mode_custom(void){
    char buf[MAX_SENT_LEN];
    printf("\nEnter your custom text (max %d chars):\n> ", MAX_SENT_LEN-2);
    if (!fgets(buf, sizeof(buf), stdin)) return;
    trim_newline(buf);
    if (strlen(buf)==0){ printf("Empty text.\n"); return; }

    printf("\nCustom Text Mode\n");
    printf("===================================\n");
    printf("Type the following:\n\n");
    printf(C_BOLD "\"%s\"" C_RESET "\n", buf);

    Attempt A = run_typing_attempt(buf, "Custom", "-");
    update_user_stats_with_attempt(&A);
}

static void mode_tutor(void){

    char sentence[MAX_SENT_LEN];
    int choice=0;
    while(1){
        printf("\nTutor Mode - base sentence source:\n");
        printf("1. Easy\n2. Medium\n3. Hard\n4. Custom\nChoice: ");
        if (scanf("%d",&choice)!=1){ clearStdinLine(); continue; }
        clearStdinLine();
        if (choice>=1 && choice<=4) break;
    }
    if (choice==4){
        printf("\nEnter custom sentence:\n> ");
        if (!fgets(sentence, sizeof(sentence), stdin)) return;
        trim_newline(sentence);
        if(strlen(sentence)==0){ printf("Empty.\n"); return; }
    } else {
        const char* diff = (choice==1) ? "Easy" : (choice==2 ? "Medium":"Hard");
        strncpy(sentence, pick_sentence(diff), sizeof(sentence)-1);
    }

    printf("\nTutor Mode: Type word-by-word.\n");
    printf(C_BOLD "Sentence: \"%s\"\n" C_RESET, sentence);

    char temp[MAX_SENT_LEN]; strncpy(temp, sentence, sizeof(temp)-1);
    char *words[256]; int wc=0;
    char *tok = strtok(temp, " ");
    while(tok && wc<256){ words[wc++] = tok; tok = strtok(NULL, " "); }

    int totalCorrect=0, totalTarget=0, totalTyped=0;
    time_t start = time(NULL);

    for(int i=0;i<wc;i++){
        printf("\nWord %d/%d: " C_BOLD "%s" C_RESET "\n", i+1, wc, words[i]);
        do_countdown_wait_enter();
        char in[256]; printf("Type: ");
        if (!fgets(in, sizeof(in), stdin)) in[0]='\0';
        trim_newline(in);

        int corr=0, tlen=(int)strlen(words[i]), ilen=(int)strlen(in);
        int m = tlen < ilen ? tlen : ilen;

        printf("Feedback: ");
        for(int k=0;k<m;k++){
            if (words[i][k]==in[k]){ printf(C_GREEN "%c" C_RESET, in[k]); corr++; }
            else { printf(C_RED "%c" C_RESET, in[k]); }
        }
        if (ilen>tlen){
            for(int k=tlen;k<ilen;k++) printf(C_RED "%c" C_RESET, in[k]);
        }
        printf("\n");

        totalCorrect += corr;
        totalTarget  += tlen;
        totalTyped   += ilen;
    }
    time_t end = time(NULL);

    double secs = difftime(end, start);
    double acc  = totalTarget>0 ? (double)totalCorrect/(double)totalTarget*100.0 : 0.0;
    double wordsTyped = totalTyped/5.0;
    double wpm = secs>0 ? (wordsTyped/secs)*60.0 : 0.0;

    printf("\n" C_BOLD "Tutor Mode Summary" C_RESET "\n");
    printf("Time: %.2f s  |  Accuracy: %.2f%%  |  WPM: %.2f (%s)\n",
           secs, acc, wpm, rank_from_wpm(wpm));

    Attempt A = {0};
    A.wpm = wpm; A.acc = acc; A.seconds = secs;
    strncpy(A.mode, "Tutor", sizeof(A.mode)-1);
    strncpy(A.difficulty, "-", sizeof(A.difficulty)-1);

    update_user_stats_with_attempt(&A);
}

static void mode_multiplayer(void){

    int choice=0;
    while(1){
        printf("\nMultiplayer - choose difficulty:\n");
        printf("1. Easy\n2. Medium\n3. Hard\nChoice: ");
        if (scanf("%d",&choice)!=1){ clearStdinLine(); continue; }
        clearStdinLine();
        if (choice>=1 && choice<=3) break;
    }
    const char* diff = (choice==1) ? "Easy" : (choice==2 ? "Medium":"Hard");
    const char* target = pick_sentence(diff);

    char player1[MAX_EMAIL], player2[MAX_EMAIL];
    printf("\nEnter Player 1 name/email: "); if (scanf("%63s", player1)!=1) return; clearStdinLine();
    printf("Enter Player 2 name/email: "); if (scanf("%63s", player2)!=1) return; clearStdinLine();

    printf("\n" C_BOLD "Both players will type the SAME sentence." C_RESET "\n");
    printf("Sentence:\n\"" C_BOLD "%s" C_RESET "\"\n", target);

    printf("\n--- %s's turn ---\n", player1);
    Attempt A1 = run_typing_attempt(target, "Multiplayer", diff);

    printf("\n--- %s's turn ---\n", player2);
    Attempt A2 = run_typing_attempt(target, "Multiplayer", diff);

    printf("\n" C_BOLD "Race Results" C_RESET "\n");
    printf("%s -> WPM: %.2f | ACC: %.2f%% | TIME: %.2fs\n", player1, A1.wpm, A1.acc, A1.seconds);
    printf("%s -> WPM: %.2f | ACC: %.2f%% | TIME: %.2fs\n", player2, A2.wpm, A2.acc, A2.seconds);

    int winner = 0;
    if (A1.wpm > A2.wpm) winner = 1;
    else if (A2.wpm > A1.wpm) winner = 2;
    else {
        if (A1.acc > A2.acc) winner = 1;
        else if (A2.acc > A1.acc) winner = 2;
        else {
            if (A1.seconds < A2.seconds) winner = 1;
            else if (A2.seconds < A1.seconds) winner = 2;
            else winner = 0;
        }
    }
    if (winner==1) printf(C_GREEN "\n Winner: %s\n" C_RESET, player1);
    else if (winner==2) printf(C_GREEN "\n Winner: %s\n" C_RESET, player2);
    else printf(C_YELLOW "\nIt's a tie!\n" C_RESET);

    if (currentUserIndex>=0){
        const char* me = users[currentUserIndex].email;
        if (strcmp(me, player1)==0){
            update_user_stats_with_attempt(&A1);
        }
        if (strcmp(me, player2)==0){
            update_user_stats_with_attempt(&A2);
        }
    }
}

static void view_profile(void){
    if (currentUserIndex<0){ printf("Not logged in.\n"); return; }
    User* u = &users[currentUserIndex];
    printf("\n" C_BOLD "Your Profile" C_RESET "\n");
    printf("Email        : %s\n", u->email);
    printf("Best WPM     : %.2f\n", u->bestWPM);
    printf("Best Accuracy: %.2f%%\n", u->bestAcc);
    printf("Total Attempts: %d\n", u->attempts);
}

static void show_leaderboard(void){
    ensure_results_csv_header();
    FILE *f = fopen(RESULTS_FILE, "r");
    if (!f){ printf("No results yet.\n"); return; }

    typedef struct { char email[MAX_EMAIL]; double wpm; double acc; char when[64]; } Row;
    Row top[10]; int tn=0;

    char line[512];
    fgets(line,sizeof(line),f);
    while(fgets(line,sizeof(line),f)){

        char ts[64]={0}, email[128]={0}, mode[32]={0}, diff[32]={0}, wpmS[32]={0}, accS[32]={0}, timeS[32]={0};
        int ok = sscanf(line, " %63[^,],%127[^,],%31[^,],%31[^,],%31[^,],%31[^,],%31[^,\n]",
                        ts,email,mode,diff,wpmS,accS,timeS);
        if (ok!=7) continue;
        double wpm = atof(wpmS);
        double acc = atof(accS);


        int pos = tn;
        if (tn<10){ pos = tn++; }
        else {

            int minIdx = 0;
            for(int i=1;i<tn;i++) if (top[i].wpm < top[minIdx].wpm) minIdx = i;
            if (wpm <= top[minIdx].wpm) continue;
            pos = minIdx;
        }
        strncpy(top[pos].email, email, MAX_EMAIL-1);
        top[pos].wpm = wpm; top[pos].acc = acc; strncpy(top[pos].when, ts, sizeof(top[pos].when)-1);
    }
    fclose(f);

    for(int i=0;i<tn;i++){
        for(int j=i+1;j<tn;j++){
            if (top[j].wpm > top[i].wpm){
                Row t = top[i]; top[i]=top[j]; top[j]=t;
            }
        }
    }

    printf("\n" C_BOLD "Leaderboard (Top %d by WPM)" C_RESET "\n", tn);
    printf("%-3s %-25s %-8s %-9s %-19s\n", "#","Email","WPM","ACC","When");
    for(int i=0;i<tn;i++){
        printf("%-3d %-25s %-8.2f %-9.2f %-19s\n", i+1, top[i].email, top[i].wpm, top[i].acc, top[i].when);
    }
}

static void show_session_stats(void){
    if (session.count==0){ printf("\nNo attempts this session yet.\n"); return; }
    double sumW=0, sumA=0, bestW=0; int bestIdx=0;
    for(int i=0;i<session.count;i++){
        sumW += session.list[i].wpm;
        sumA += session.list[i].acc;
        if (session.list[i].wpm > bestW){ bestW = session.list[i].wpm; bestIdx=i; }
    }
    double avgW = sumW / session.count;
    double avgA = sumA / session.count;

    printf("\n" C_BOLD "Session Stats" C_RESET "\n");
    printf("Attempts: %d\n", session.count);
    printf("Average WPM: %.2f | Average Accuracy: %.2f%%\n", avgW, avgA);
    printf("Best Attempt -> WPM: %.2f, ACC: %.2f%%, Mode: %s, Diff: %s\n",
        session.list[bestIdx].wpm, session.list[bestIdx].acc, session.list[bestIdx].mode, session.list[bestIdx].difficulty);

    printf("\nWPM Progress Graph:\n");
    for(int i=0;i<session.count;i++){
        int bars = (int)(session.list[i].wpm/2.0);
        if (bars<0) bars=0; if (bars>60) bars=60;
        printf("Attempt %2d: ", i+1);
        for(int b=0;b<bars;b++) putchar('*');
        printf(" (%.2f)\n", session.list[i].wpm);
    }
}

static void welcome_banner(void){
    printf("\n========================================\n");
    printf(" Created by:\n");
    printf("1. Md Nazmus Sakib (ID: 41240102036)\n");
    printf("2. Sami Al Sayed   (ID: 41240102037)\n");
    printf("3. Fatema Jannat   (ID: 41240102079)\n");
    printf("========================================\n");
}

static void main_menu(void){
    int choice=0;
    while(1){
        printf("\n========= Typing Master =========\n");
        printf("Logged in as: %s\n", users[currentUserIndex].email);
        printf("---------------------------------\n");
        printf("1. Play (Default Mode)\n");
        printf("2. Custom Text Mode\n");
        printf("4. Multiplayer Race\n");
        printf("5. View Profile\n");
        printf("6. Leaderboard\n");
        printf("7. Session Stats\n");
        printf("8. Logout\n");
        printf("---------------------------------\n");
        printf("Choose: ");
        if (scanf("%d", &choice)!=1){ clearStdinLine(); continue; }
        clearStdinLine();

        switch(choice){
            case 1: mode_default(); break;
            case 2: mode_custom(); break;
            case 3: mode_tutor(); break;
            case 4: mode_multiplayer(); break;
            case 5: view_profile(); pauseEnter(); break;
            case 6: show_leaderboard(); pauseEnter(); break;
            case 7: show_session_stats(); pauseEnter(); break;
            case 8: return;
            default: printf("Invalid.\n"); break;
        }
    }
}

int main(void){
#ifdef _WIN32

HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE){
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)){
            dwMode |= 0x0004;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif

    load_users();
    ensure_results_csv_header();
    srand((unsigned int)time(NULL));

    int loggedIn = 0;
    while (!loggedIn){
        int choice=0;
        printf("\n========= Welcome to Typing Tester Game =========\n");
        printf("1. Login\n");
        printf("2. Register\n");
        printf("Choose an option (1/2): ");
        if (scanf("%d", &choice)!=1){ clearStdinLine(); continue; }
        clearStdinLine();

        switch(choice){
            case 1: loggedIn = login_user(); break;
            case 2: register_user(); break;
            default: printf("Invalid choice. Try again.\n"); break;
        }
    }

    welcome_banner();
    main_menu();

    printf("\n" C_GREEN "Goodbye! Keep practicing and leveling up!" C_RESET "\n");
    return 0;
}
