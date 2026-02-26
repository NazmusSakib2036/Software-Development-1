#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define C_RESET "\033[0m"
#define C_BOLD "\033[1m"
#define C_RED "\033[31m"
#define C_GREEN "\033[32m"
#define C_YELLOW "\033[33m"
#define C_BLUE "\033[34m"
#define C_CYAN "\033[36m"

#define MAX_USERS 100

typedef struct
{
    char username[50];
    char password[50];
} User;

typedef struct
{
    double wpm;
    double acc;
} Attempt;

typedef struct
{
    Attempt list[100];
    int count;
} Session;

User current_user;
int logged_in = 0;
Session session;
User users[MAX_USERS];
int user_count = 0;

static void clearStdinLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

static void pauseEnter(void)
{
    printf("\nPress Enter to continue...");
    getchar();
}

static void trim_newline(char *s)
{
    s[strcspn(s, "\n")] = '\0';
}

static int find_user(const char *username, User *out)
{
    for (int i = 0; i < user_count; i++)
    {
        if (strcmp(users[i].username, username) == 0)
        {
            if (out)
            {
                *out = users[i];
            }
            return 1;
        }
    }
    return 0;
}

static void register_user(void)
{
    char u[50], p[50];
    printf("Enter new username: ");
    fgets(u, sizeof(u), stdin);
    trim_newline(u);

    if (find_user(u, NULL))
    {
        printf(C_RED "User already exists!\n" C_RESET);
        return;
    }

    if (user_count >= MAX_USERS)
    {
        printf(C_RED "Maximum number of users reached!\n" C_RESET);
        return;
    }

    printf("Enter password: ");
    fgets(p, sizeof(p), stdin);
    trim_newline(p);

    strcpy(users[user_count].username, u);
    strcpy(users[user_count].password, p);
    user_count++;

    printf(C_GREEN "User registered successfully!\n" C_RESET);
}

static int login_user(void)
{
    char u[50], p[50];
    printf("Enter username: ");
    fgets(u, sizeof(u), stdin);
    trim_newline(u);

    User temp;
    if (!find_user(u, &temp))
    {
        printf(C_RED "User not found!\n" C_RESET);
        return 0;
    }

    printf("Enter password: ");
    fgets(p, sizeof(p), stdin);
    trim_newline(p);

    if (strcmp(temp.password, p) == 0)
    {
        current_user = temp;
        logged_in = 1;
        printf(C_GREEN "Login successful!\n" C_RESET);
        return 1;
    }
    else
    {
        printf(C_RED "Wrong password!\n" C_RESET);
        return 0;
    }
}

static void save_result(double wpm, double acc)
{
    if (session.count < 100)
    {
        session.list[session.count].wpm = wpm;
        session.list[session.count].acc = acc;
        session.count++;
    }
}

static void typing_test(const char *text)
{
    printf("\n" C_BOLD "Type the following text:" C_RESET "\n%s\n\n", text);

    char input[1024];
    clock_t start = clock();
    fgets(input, sizeof(input), stdin);
    clock_t end = clock();

    trim_newline(input);
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    int chars = strlen(text);
    int correct = 0;
    for (int i = 0; i < (int)strlen(input) && i < chars; i++)
    {
        if (input[i] == text[i])
            correct++;
    }
    double acc = (double)correct / chars * 100.0;
    double wpm = ((double)strlen(input) / 5.0) / (elapsed / 60.0);

    printf("WPM: %.2f | Accuracy: %.2f%%\n", wpm, acc);

    save_result(wpm, acc);
}

static void mode_default(void)
{
    const char *texts[] = {
        "The quick brown fox jumps over the lazy dog.",
        "Typing is a skill that improves with practice.",
        "C programming gives you power and flexibility."};
    int r = rand() % 3;
    typing_test(texts[r]);
}

static void mode_custom(void)
{
    char buf[1024];
    printf("Enter your custom text: ");
    fgets(buf, sizeof(buf), stdin);
    trim_newline(buf);
    typing_test(buf);
}

static void mode_tutor(void)
{
    printf("\nTutor Mode: Practice common words.\n");
    const char *words[] = {"apple", "banana", "keyboard", "computer", "practice"};
    for (int i = 0; i < 5; i++)
    {
        typing_test(words[i]);
    }
}

static void mode_multiplayer(void)
{
    printf("\n" C_BOLD "Multiplayer Mode" C_RESET " (simulate two users)\n");
    printf("Player 1:\n");
    mode_default();
    printf("Player 2:\n");
    mode_default();
    printf("Compare results manually.\n");
}

static void show_session_stats(void)
{
    if (session.count == 0)
    {
        printf("\nNo attempts this session yet.\n");
        return;
    }

    double sumW = 0, sumA = 0, bestW = 0, bestA = 0;
    for (int i = 0; i < session.count; i++)
    {
        sumW += session.list[i].wpm;
        sumA += session.list[i].acc;
        if (session.list[i].wpm > bestW)
            bestW = session.list[i].wpm;
        if (session.list[i].acc > bestA)
            bestA = session.list[i].acc;
    }
    printf("\n" C_BOLD "Session Summary" C_RESET "\n");
    printf("Attempts: %d\n", session.count);
    printf("Average WPM: %.2f\n", sumW / session.count);
    printf("Average ACC: %.2f%%\n", sumA / session.count);
    printf("Best WPM   : %.2f\n", bestW);
    printf("Best ACC   : %.2f%%\n", bestA);
}

static void main_menu(void)
{
    while (1)
    {
        printf("\n\n" C_BOLD "==== Typing Enhance Main Menu ====" C_RESET "\n");
        printf("1. Default Mode\n");
        printf("2. Custom Text Mode\n");
        printf("3. Tutor Mode\n");
        printf("4. Multiplayer Mode\n");
        printf("7. Logout\n");
        printf("Choice: ");

        int choice = 0;
        if (scanf("%d", &choice) != 1)
        {
            clearStdinLine();
            continue;
        }
        clearStdinLine();

        switch (choice)
        {
        case 1:
            mode_default();
            break;
        case 2:
            mode_custom();
            break;
        case 3:
            mode_tutor();
            break;
        case 4:
            mode_multiplayer();
            break;
        case 7:
            printf(C_YELLOW "Logging out...\n" C_RESET);
            return;
        default:
            printf("Invalid choice.\n");
        }
        pauseEnter();
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));

    while (1)
    {
        printf("\n\n" C_BOLD "==== Welcome to Typing Enhance ====" C_RESET "\n");
        printf("1. Login\n");
        printf("2. Register\n");
        printf("3. Exit\n");
        printf("Choice: ");

        int choice = 0;
        if (scanf("%d", &choice) != 1)
        {
            clearStdinLine();
            continue;
        }
        clearStdinLine();

        if (choice == 1)
        {
            if (login_user())
            {
                main_menu();
            }
        }
        else if (choice == 2)
        {
            register_user();
        }
        else if (choice == 3)
        {
            printf(C_CYAN "Goodbye!\n" C_RESET);
            break;
        }
        else
        {
            printf("Invalid choice.\n");
        }
    }
    return 0;
}