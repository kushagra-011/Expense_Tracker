#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct tracker{
    char des[100];
    int amount_in_cents;
}arr[100];
int count=0;

enum input_status {
    INPUT_END,
    INPUT_OK,
    INPUT_TOO_LONG
};


static enum input_status read_line(char *input, int capacity, FILE *source) {
    if (fgets(input, capacity, source)==NULL) {
        return INPUT_END;
    }

    char *newline=strchr(input, '\n');
    if (newline!=NULL) {
        *newline='\0';
        return INPUT_OK;
    }

    int character=fgetc(source);
    if (character == '\n') {
        return INPUT_OK;
    }
    if (character==EOF) {
        return ferror(source) ? INPUT_END : INPUT_OK;
    }

    do {
        character=fgetc(source);
    } while (character != '\n' && character != EOF);
    return INPUT_TOO_LONG;
}

static int parse_integer(const char *input, int *value) {
    char *end;
    errno = 0;
    long number = strtol(input, &end, 10);
    if (end == input || errno == ERANGE || number < INT_MIN || number > INT_MAX) {
        return 0;
    }

    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return 0;
    }

    *value = (int)number;
    return 1;
}

int add_expense(const char *description, int amount_in_cents) {
    if (description == NULL || amount_in_cents <= 0 ||
        count >= (int)(sizeof arr / sizeof arr[0])) {
        return 0;
    }

    if (strlen(description) >= sizeof arr[0].des) {
        return 0;
    }

    strcpy(arr[count].des, description);
    arr[count].amount_in_cents = amount_in_cents;
    count++;
    return 1;
}

int save_expense(const char *description, int amount_in_cents) {
    FILE *file = fopen("expenses.txt", "a");
    if (file == NULL) {
        return 0;
    }

    int written = fprintf(file, "%d %s\n", amount_in_cents, description);
    int close_result = fclose(file);

    if (written < 0 || close_result == EOF) {
        return 0;
    }

    return 1;
}

static void load_expenses(void) {
    FILE *file = fopen("expenses.txt", "r");
    if (file == NULL) {
        if (errno != ENOENT) {
            puts("Could not open expenses.txt.");
        }
        return;
    }

    char line[128];
    enum input_status status;
    while ((status = read_line(line, sizeof line, file)) != INPUT_END) {
        if (status == INPUT_TOO_LONG) {
            continue;
        }

        char *separator = strchr(line, ' ');
        if (separator == NULL) {
            continue;
        }

        *separator = '\0';
        int amount_in_cents;
        if (parse_integer(line, &amount_in_cents)) {
            add_expense(separator + 1, amount_in_cents);
        }
    }

    if (ferror(file)) {
        puts("Could not finish reading expenses.txt.");
    }
    fclose(file);
}

static void prompt_for_expense(void) {
    char description[sizeof arr[0].des];
    char amount[64];
    int amount_in_cents;

    printf("Enter description: ");
    enum input_status status = read_line(description, sizeof description, stdin);
    if (status == INPUT_END) {
        return;
    }
    if (status == INPUT_TOO_LONG) {
        puts("Description is too long.");
        return;
    }

    printf("Enter amount in cents: ");
    status = read_line(amount, sizeof amount, stdin);
    if (status == INPUT_END) {
        return;
    }
    if (status != INPUT_OK || !parse_integer(amount, &amount_in_cents) ||
        amount_in_cents <= 0) {
        puts("Enter a positive whole number of cents.");
        return;
    }

    if (add_expense(description, amount_in_cents)) {
        puts("Expense added.");

        if (!save_expense(description, amount_in_cents)) {
            puts("Could not save the expense to disk.");
        }
    }
    else {
    puts("Expense list is full.");
}
}

void list_expense(){
    int j=0;
    if(count==0){
        puts("No Entries Yet");
    }
    while(j!=count){
        printf("%s",arr[j].des);
        printf(": $");
        printf("%.2f\n",arr[j].amount_in_cents/100.0);
        j++;
    }
}

void total_expense(){
    long long total=0;
    if(count==0){
        puts("No Entries Yet");
    }
    for(int i=0;i<count;i++){
        total+=arr[i].amount_in_cents;
    }
    printf("$%.2f\n",total/100.0);
}

int main(){
    load_expenses();
    // struct tracker lunch;
    // lunch.amount_in_cents=1205;
    // float total=lunch.amount_in_cents/100.0;
    // printf("%.2f",total);
    printf("\n1. Add Expense\n2. List Expense\n3. Show Total\n4. Exit\n");
    char input[64];
    while(1){
        printf("Enter Choice:");
        enum input_status status = read_line(input, sizeof input, stdin);
        if (status == INPUT_END) {
            break;
        }

        int choice;
        if (status != INPUT_OK || !parse_integer(input, &choice)) {
            printf("ERROR\n");
            continue;
        }

        switch(choice){
            case 1:
                prompt_for_expense();
                break;
            case 2:
                list_expense();
                break;
            case 3:
                total_expense();
                break;
            case 4:
                printf("EXIT\n");
                return 0;
            default:
                printf("ERROR\n");
                break;
        }

    }
    return 0;
}
