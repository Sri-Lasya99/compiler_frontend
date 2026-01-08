#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TABLE_SIZE 100
//  Symbol table 
struct Symbol {
    char name[30];
    char type[10];
    char value[50];
    struct Symbol* next;
};
struct Symbol* hashTable[TABLE_SIZE];

int hash_idx(const char* s) {
    int sum = 0;
    for (int i = 0; s[i]; i++) sum += (unsigned char)s[i];
    return sum % TABLE_SIZE;
}

void insertSymbol(const char* name, const char* type, const char* value) {
    int idx = hash_idx(name);
    struct Symbol* node = malloc(sizeof(struct Symbol));
    strcpy(node->name, name);
    strcpy(node->type, type);
    strcpy(node->value, value);
    node->next = hashTable[idx];
    hashTable[idx] = node;
    printf("[Symbol Table] Inserted: %s = %s (%s)\n", name, value, type);
}

// Simple expression tree placeholder 
struct Node {
    char data[50];
    struct Node* left;
    struct Node* right;
};
struct Node* createNode(const char* s) {
    struct Node* n = malloc(sizeof(struct Node));
    strcpy(n->data, s);
    n->left = n->right = NULL;
    return n;
}
void printTree(struct Node* r) {
    if (!r) return;
    printf("%s ", r->data);
}

// Tokenizer
int tokenize(const char* line, char tokens[][60]) {
    int i = 0, n = strlen(line), t = 0;
    while (i < n) {
        while (i < n && isspace((unsigned char)line[i])) i++;
        if (i >= n) break;

        if (line[i] == '"') {
            int j = 0;
            tokens[t][j++] = line[i++];
            while (i < n && line[i] != '"') tokens[t][j++] = line[i++];
            if (i < n && line[i] == '"') tokens[t][j++] = line[i++];
            tokens[t][j] = '\0';
            t++;
            continue;
        }

        if (isalpha((unsigned char)line[i]) || line[i] == '_') {
            int j = 0;
            while (i < n && (isalnum((unsigned char)line[i]) || line[i] == '_'))
                tokens[t][j++] = line[i++];
            tokens[t][j] = '\0';
            t++;
            continue;
        }

        if (isdigit((unsigned char)line[i])) {
            int j = 0;
            while (i < n && isdigit((unsigned char)line[i]))
                tokens[t][j++] = line[i++];
            tokens[t][j] = '\0';
            t++;
            continue;
        }

        tokens[t][0] = line[i++];
        tokens[t][1] = '\0';
        t++;
    }
    return t;
}
//  Helper checks 
int is_valid_identifier(const char* s) {
    if (!s || !s[0]) return 0;
    if (!(isalpha((unsigned char)s[0]) || s[0] == '_')) return 0;
    for (int i = 1; s[i]; i++)
        if (!(isalnum((unsigned char)s[i]) || s[i] == '_')) return 0;
    return 1;
}

int is_number(const char* s) {
    if (!s || !s[0]) return 0;
    for (int i = 0; s[i]; i++)
        if (!isdigit((unsigned char)s[i])) return 0;
    return 1;}
int is_string_literal(const char* s) {
    int len = strlen(s);
    return (len >= 2 && s[0] == '"' && s[len - 1] == '"');
}

//  Parser 
void parse(char tokens[][60], int count) {
    if (count == 0) return;

    printf("[Lexer] Tokens: ");
    for (int i = 0; i < count; i++) {
        printf("%s", tokens[i]);
        if (i < count - 1) printf(", ");
    }
    printf("\n");

    int errorFlag = 0;

    const char* type = tokens[0];
    if (!(strcmp(type, "int") == 0 || strcmp(type, "char") == 0 || strcmp(type, "float") == 0)) {
        printf("[Parser Error] Expected a valid type (int/char/float)\n");
        errorFlag = 1;
    }

    if (count < 2 || !is_valid_identifier(tokens[1])) {
        printf("[Parser Error] Invalid or missing identifier\n");
        errorFlag = 1;
    }

    if (strcmp(tokens[count - 1], ";") != 0) {
        printf("[Parser Error] Missing semicolon ';'\n");
        errorFlag = 1;
    }

    int isArray = (count >= 4 && strcmp(tokens[2], "[") == 0);
    int hasAssign = 0;
    for (int i = 2; i < count; i++)
        if (strcmp(tokens[i], "=") == 0)
            hasAssign = 1;

    if (isArray) {
        if (strcmp(tokens[count - 2], "]") != 0) {
            printf("[Parser Error] Missing closing ']'\n");
            errorFlag = 1;
        } else {
            if (!is_number(tokens[3])) {
                printf("[Parser Error] Invalid array size (must be number)\n");
                errorFlag = 1;
            }
        }

        if (hasAssign) {
            if (!is_string_literal(tokens[5])) {
                printf("[Parser Error] Invalid array assignment. Only string literal allowed\n");
                errorFlag = 1;
            } else if (strcmp(type, "char") != 0) {
                printf("[Parser Error] Type mismatch: array initializer must be string for char[]\n");
                errorFlag = 1;
            }
        }
    }

    if (hasAssign && !isArray) {
        if (!(is_number(tokens[3]) || is_string_literal(tokens[3]) || is_valid_identifier(tokens[3]))) {
            printf("[Parser Error] Invalid assignment value\n");
            errorFlag = 1;
        }

        if ((strcmp(type, "int") == 0 || strcmp(type, "float") == 0) && is_string_literal(tokens[3])) {
            printf("[Parser Error] Type mismatch: assigning string to %s\n", type);
            errorFlag = 1;
        }

        if (strcmp(type, "char") == 0 && is_number(tokens[3])) {
            printf("[Parser Error] Type mismatch: assigning number to char[] is not allowed\n");
            errorFlag = 1;
        }
    }

    if (errorFlag) return;

    if (isArray) {
        insertSymbol(tokens[1], type, "array");
        printf("[Parser] Valid array declaration\n");
    } else if (hasAssign) {
        struct Node* expr = createNode(tokens[3]);
        printf("[Parser] Expression tree: ");
        printTree(expr);
        printf("\n");
        insertSymbol(tokens[1], type, tokens[3]);
        printf("[Parser] Valid assignment\n");
    } else {
        insertSymbol(tokens[1], type, "uninitialized");
        printf("[Parser] Valid declaration\n");
    }
}
int main() {
    char line[256];
    char tokens[40][60];

    printf("== Simple Compiler Front-End  ==\n");
    printf("Enter declarations ('exit' to stop)\n");

    for (int i = 0; i < TABLE_SIZE; i++) hashTable[i] = NULL;

    while (1) {
        printf("> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "exit") == 0) break;
        if (strlen(line) == 0) continue;

        int cnt = tokenize(line, tokens);
        parse(tokens, cnt);
    }

    printf("\n== Symbol Table ==\n");
    for (int i = 0; i < TABLE_SIZE; i++) {
        struct Symbol* p = hashTable[i];
        while (p) {
            printf("Name: %s | Type: %s | Value: %s\n", p->name, p->type, p->value);
            p = p->next;
        }
    }

    return 0;
}