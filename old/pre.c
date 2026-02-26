#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

#define MAX_USERS 10
#define MAX_EMAIL 50
#define MAX_PASS 30

typedef struct {
    char email[MAX_EMAIL];
    char password[MAX_PASS];
} User;

User users[MAX_USERS];
int userCount = 0;

void welcome() {
    printf("\n========================================\n");
    printf(" Created by: 1. Md Nazmus Sakib  id => 41240102036\n");
    printf(" 2. Sami Al Sayed id => 41240102037\n");
    printf(" 3. Fatema Jannat id => 41240102079\n");
    printf("========================================\n");
}

int main() {

    char *targets[] = {
        "The future belongs to those who believe in the beauty of their dreams.",
    };
    int numTargets = sizeof(targets) / sizeof(targets[0]);

    srand(time(NULL));
    int randomIndex = rand() % numTargets;
    char *target = targets[randomIndex];

    char input[1000];
    int i, correctChars = 0;
    time_t start, end;
    double timeTaken;

    printf("\nTyping Enhance\n");
    printf("===================================\n");
    printf("Type the following sentence:\n\n");
    printf("\"%s\"\n", target);
    printf("\nPress Enter when you're ready to start...\n");
    getchar();

    time(&start);
    printf("\nStart typing:\n");
    fgets(input, sizeof(input), stdin);
    time(&end);

    timeTaken = difftime(end, start);

    int targetLength = strlen(target);
    int inputLength = strlen(input);

    if (input[inputLength - 1] == '\n') {
        input[inputLength - 1] = '\0';
        inputLength--;
    }

    for (i = 0; i < targetLength && i < inputLength; i++) {
        if (target[i] == input[i]) {
            correctChars++;
        }
    }

    double accuracy = ((double)correctChars / targetLength) * 100.0;
    double wordsTyped = inputLength / 5.0;
    double wpm = timeTaken > 0 ? (wordsTyped / timeTaken) * 60.0 : 0;

    printf("\n===================================\n");
    printf("Results:\n");
    printf("Time Taken: %.2f seconds\n", timeTaken);
    printf("Accuracy  : %.2f%%\n", accuracy);
    printf("WPM       : %.2f\n", wpm);
    printf("===================================\n");

    return 0;
}