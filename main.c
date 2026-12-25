#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <strings.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#define STR_LEN 120
#define JSON_FILE "complaints.json"

typedef struct {
    char id[24];
    char student[STR_LEN];
    char title[STR_LEN];
    char location[80];
    char category[60];
    char handler[60];
    char priority[20]; // High, Medium, Low
    char status[30];   // Pending, In Progress, Resolved, Reopened
    char sla[32];
    int upvotes;
    char resolutionNote[160];
    char history[280];
} Complaint;

typedef struct Node {
    Complaint data;
    struct Node *next;
} Node;

// Undo Stack Node (DSA Stack for Rollback)
typedef struct UndoNode {
    char actionType[24]; // "ADD" or "UPDATE"
    Complaint snapshot;
    struct UndoNode *next;
} UndoNode;

Node *head = NULL;
UndoNode *undoTop = NULL;
int nextIdNum = 101;

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void trimNewline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

void toLowerCopy(const char *src, char *dst, size_t dstSize) {
    size_t i = 0;
    while (src[i] != '\0' && i + 1 < dstSize) {
        dst[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

int getPriorityWeight(const char *priority) {
    if (strcasecmp(priority, "High") == 0) return 3;
    if (strcasecmp(priority, "Medium") == 0) return 2;
    return 1;
}

const char *getSlaForPriority(const char *priority) {
    if (strcasecmp(priority, "High") == 0) return "24h SLA";
    if (strcasecmp(priority, "Medium") == 0) return "72h SLA";
    return "7d SLA";
}

const char *getHandlerForCategory(const char *category) {
    if (strcasecmp(category, "Laboratory") == 0) return "Lab Technician";
    if (strcasecmp(category, "Hostel") == 0) return "Hostel Warden";
    if (strcasecmp(category, "Library") == 0) return "Chief Librarian";
    if (strcasecmp(category, "Sports") == 0) return "PE Officer";
    return "Facilities Desk";
}

const char *suggestCategoryFromTitle(const char *title) {
    char low[STR_LEN];
    toLowerCopy(title, low, sizeof(low));
    if (strstr(low, "lab") || strstr(low, "pc") || strstr(low, "computer") || strstr(low, "compiler"))
        return "Laboratory";
    if (strstr(low, "hostel") || strstr(low, "hot water") || strstr(low, "mess") || strstr(low, "room"))
        return "Hostel";
    if (strstr(low, "field") || strstr(low, "ground") || strstr(low, "cricket") || strstr(low, "football") || strstr(low, "court"))
        return "Sports";
    if (strstr(low, "book") || strstr(low, "library") || strstr(low, "journal"))
        return "Library";
    if (strstr(low, "projector") || strstr(low, "classroom") || strstr(low, "board") || strstr(low, "fan"))
        return "Classroom";
    return NULL;
}

int getNodeScore(const Complaint *c) {
    return getPriorityWeight(c->priority) * 100 + c->upvotes;
}

void pushUndo(const char *actionType, Complaint snapshot) {
    UndoNode *u = (UndoNode *)malloc(sizeof(UndoNode));
    if (!u) return;
    strcpy(u->actionType, actionType);
    u->snapshot = snapshot;
    u->next = undoTop;
    undoTop = u;
}

void jsonEscape(const char *src, char *dst, size_t dstSize) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 2 < dstSize; i++) {
        if (src[i] == '"' || src[i] == '\\') {
            dst[j++] = '\\';
        }
        dst[j++] = src[i];
    }
    dst[j] = '\0';
}

void saveComplaintsToJSON(void) {
    FILE *fp = fopen(JSON_FILE, "w");
    if (!fp) {
        printf("[Warning] Could not write %s\n", JSON_FILE);
        return;
    }

    fprintf(fp, "[\n");
    Node *curr = head;
    while (curr != NULL) {
        char eId[64], eStu[256], eTitle[256], eLoc[160], eCat[128], eHnd[128], ePrio[64], eStat[64], eSla[64], eNote[320], eHist[560];
        jsonEscape(curr->data.id, eId, sizeof(eId));
        jsonEscape(curr->data.student, eStu, sizeof(eStu));
        jsonEscape(curr->data.title, eTitle, sizeof(eTitle));
        jsonEscape(curr->data.location, eLoc, sizeof(eLoc));
        jsonEscape(curr->data.category, eCat, sizeof(eCat));
        jsonEscape(curr->data.handler, eHnd, sizeof(eHnd));
        jsonEscape(curr->data.priority, ePrio, sizeof(ePrio));
        jsonEscape(curr->data.status, eStat, sizeof(eStat));
        jsonEscape(curr->data.sla, eSla, sizeof(eSla));
        jsonEscape(curr->data.resolutionNote, eNote, sizeof(eNote));
        jsonEscape(curr->data.history, eHist, sizeof(eHist));

        fprintf(fp,
                "  {\n"
                "    \"id\": \"%s\",\n"
                "    \"student\": \"%s\",\n"
                "    \"title\": \"%s\",\n"
                "    \"location\": \"%s\",\n"
                "    \"category\": \"%s\",\n"
                "    \"handler\": \"%s\",\n"
                "    \"priority\": \"%s\",\n"
                "    \"status\": \"%s\",\n"
                "    \"sla\": \"%s\",\n"
                "    \"upvotes\": %d,\n"
                "    \"resolutionNote\": \"%s\",\n"
                "    \"history\": \"%s\"\n"
                "  }%s\n",
                eId, eStu, eTitle, eLoc, eCat, eHnd, ePrio, eStat, eSla,
                curr->data.upvotes, eNote, eHist,
                (curr->next != NULL) ? "," : "");
        curr = curr->next;
    }
    fprintf(fp, "]\n");
    fclose(fp);
}

int extractJsonField(const char *obj, const char *key, char *out, size_t outSize) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *pos = strstr(obj, pattern);
    if (!pos) return 0;

    pos = strchr(pos + strlen(pattern), ':');
    if (!pos) return 0;
    pos++;
    while (*pos == ' ' || *pos == '\t' || *pos == '\n' || *pos == '\r') pos++;
    if (*pos != '"') return 0;
    pos++;

    size_t idx = 0;
    while (*pos != '\0' && *pos != '"' && idx + 1 < outSize) {
        if (*pos == '\\' && *(pos + 1) != '\0') {
            pos++;
        }
        out[idx++] = *pos++;
    }
    out[idx] = '\0';
    return 1;
}

int extractJsonInt(const char *obj, const char *key, int defaultVal) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *pos = strstr(obj, pattern);
    if (!pos) return defaultVal;
    pos = strchr(pos + strlen(pattern), ':');
    if (!pos) return defaultVal;
    return atoi(pos + 1);
}

void insertSorted(Complaint item) {
    Node *newNode = (Node *)malloc(sizeof(Node));
    if (!newNode) {
        printf("[Error] Memory allocation failed.\n");
        return;
    }
    newNode->data = item;
    newNode->next = NULL;

    int score = getNodeScore(&item);
    if (head == NULL || score > getNodeScore(&head->data)) {
        newNode->next = head;
        head = newNode;
    } else {
        Node *curr = head;
        while (curr->next != NULL && getNodeScore(&curr->next->data) >= score) {
            curr = curr->next;
        }
        newNode->next = curr->next;
        curr->next = newNode;
    }
}

void reSortList(void) {
    Node *sorted = NULL;
    Node *curr = head;
    while (curr != NULL) {
        Node *next = curr->next;
        int score = getNodeScore(&curr->data);
        if (sorted == NULL || score > getNodeScore(&sorted->data)) {
            curr->next = sorted;
            sorted = curr;
        } else {
            Node *s = sorted;
            while (s->next != NULL && getNodeScore(&s->next->data) >= score) {
                s = s->next;
            }
            curr->next = s->next;
            s->next = curr;
        }
        curr = next;
    }
    head = sorted;
}

void loadComplaintsFromJSON(void) {
    FILE *fp = fopen(JSON_FILE, "r");
    if (!fp) return;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);
    if (size <= 0) {
        fclose(fp);
        return;
    }

    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) {
        fclose(fp);
        return;
    }
    size_t readLen = fread(buf, 1, (size_t)size, fp);
    buf[readLen] = '\0';
    fclose(fp);

    const char *cursor = buf;
    while ((cursor = strchr(cursor, '{')) != NULL) {
        const char *endObj = strchr(cursor, '}');
        if (!endObj) break;

        size_t objLen = (size_t)(endObj - cursor + 1);
        char *objStr = (char *)malloc(objLen + 1);
        if (!objStr) break;
        memcpy(objStr, cursor, objLen);
        objStr[objLen] = '\0';

        Complaint c = {"", "", "", "Main Campus", "Laboratory", "Lab Technician", "Low", "Pending", "7d SLA", 1, "", "Created -> Pending"};
        if (extractJsonField(objStr, "id", c.id, sizeof(c.id)) &&
            extractJsonField(objStr, "student", c.student, sizeof(c.student)) &&
            extractJsonField(objStr, "title", c.title, sizeof(c.title))) {
            extractJsonField(objStr, "location", c.location, sizeof(c.location));
            extractJsonField(objStr, "category", c.category, sizeof(c.category));
            extractJsonField(objStr, "handler", c.handler, sizeof(c.handler));
            extractJsonField(objStr, "priority", c.priority, sizeof(c.priority));
            extractJsonField(objStr, "status", c.status, sizeof(c.status));
            extractJsonField(objStr, "sla", c.sla, sizeof(c.sla));
            extractJsonField(objStr, "resolutionNote", c.resolutionNote, sizeof(c.resolutionNote));
            extractJsonField(objStr, "history", c.history, sizeof(c.history));
            c.upvotes = extractJsonInt(objStr, "upvotes", 1);

            if (c.location[0] == '\0') strcpy(c.location, "Main Campus");
            if (c.category[0] == '\0') strcpy(c.category, "Laboratory");
            if (c.handler[0] == '\0') strcpy(c.handler, getHandlerForCategory(c.category));
            if (c.priority[0] == '\0') strcpy(c.priority, "Low");
            if (c.status[0] == '\0') strcpy(c.status, "Pending");
            if (c.sla[0] == '\0') strcpy(c.sla, getSlaForPriority(c.priority));
            if (c.history[0] == '\0') snprintf(c.history, sizeof(c.history), "Created -> %s", c.status);

            int num = 0;
            if (sscanf(c.id, "CMP-%d", &num) == 1 && num >= nextIdNum) {
                nextIdNum = num + 1;
            }
            insertSorted(c);
        }

        free(objStr);
        cursor = endObj + 1;
    }

    free(buf);
}

void checkSimilarComplaints(const char *title) {
    char lowTitle[STR_LEN];
    toLowerCopy(title, lowTitle, sizeof(lowTitle));

    Node *curr = head;
    int matchCount = 0;
    while (curr != NULL) {
        char currLowTitle[STR_LEN];
        toLowerCopy(curr->data.title, currLowTitle, sizeof(currLowTitle));
        if (strstr(currLowTitle, lowTitle) != NULL || strstr(lowTitle, currLowTitle) != NULL) {
            if (matchCount == 0) {
                printf("\n[DSA Duplicate Alert] Similar complaint already exists across campus:\n");
            }
            printf("  - %s (%s @ %s | Upvotes: %d | %s): %s\n",
                   curr->data.id, curr->data.category, curr->data.location,
                   curr->data.upvotes, curr->data.status, curr->data.title);
            matchCount++;
        }
        curr = curr->next;
    }
}

void addComplaint(void) {
    Complaint c;
    snprintf(c.id, sizeof(c.id), "CMP-%d", nextIdNum++);

    printf("Enter Student Username / USN: ");
    fgets(c.student, sizeof(c.student), stdin);
    trimNewline(c.student);

    printf("Enter Complaint Title: ");
    fgets(c.title, sizeof(c.title), stdin);
    trimNewline(c.title);

    checkSimilarComplaints(c.title);
    const char *suggested = suggestCategoryFromTitle(c.title);
    if (suggested) {
        printf("[Smart Hint] Suggested Category for this title: %s\n", suggested);
    }

    printf("Enter Location / Room (e.g., CS Lab 2, Hostel B-204): ");
    fgets(c.location, sizeof(c.location), stdin);
    trimNewline(c.location);
    if (c.location[0] == '\0') strcpy(c.location, "Main Campus");

    printf("Enter Category (Laboratory / Classroom / Hostel / Library / Sports): ");
    fgets(c.category, sizeof(c.category), stdin);
    trimNewline(c.category);
    if (c.category[0] == '\0') strcpy(c.category, suggested ? suggested : "Laboratory");

    strcpy(c.handler, getHandlerForCategory(c.category));

    int pChoice;
    printf("Select Priority (1. High, 2. Medium, 3. Low): ");
    if (scanf("%d", &pChoice) != 1) {
        clearInputBuffer();
        pChoice = 3;
    } else {
        clearInputBuffer();
    }

    if (pChoice == 1) strcpy(c.priority, "High");
    else if (pChoice == 2) strcpy(c.priority, "Medium");
    else strcpy(c.priority, "Low");

    strcpy(c.status, "Pending");
    strcpy(c.sla, getSlaForPriority(c.priority));
    c.upvotes = 1;
    c.resolutionNote[0] = '\0';
    snprintf(c.history, sizeof(c.history), "Submitted -> %s (%s)", c.handler, c.sla);

    insertSorted(c);
    pushUndo("ADD", c);
    saveComplaintsToJSON();

    printf("\n[SUCCESS] %s | Location: %s | Handler: %s | Priority: %s (%s)\n",
           c.id, c.location, c.handler, c.priority, c.sla);
}

void displayComplaints(void) {
    if (head == NULL) {
        printf("\nNo complaints found.\n");
        return;
    }

    int total = 0, high = 0, open = 0, progress = 0, resolved = 0;
    int lab = 0, cls = 0, hst = 0, lib = 0, spt = 0;

    printf("\n-----------------------------------------------------------------------------------------------------------------------------\n");
    printf("%-8s | %-11s | %-20s | %-13s | %-14s | %-7s | %-5s | %-11s\n",
           "ID", "Student", "Title", "Location", "Handler", "Prio", "Votes", "Status");
    printf("-----------------------------------------------------------------------------------------------------------------------------\n");

    Node *curr = head;
    while (curr != NULL) {
        total++;
        if (strcasecmp(curr->data.priority, "High") == 0) high++;
        if (strcasecmp(curr->data.status, "Pending") == 0 || strcasecmp(curr->data.status, "Reopened") == 0) open++;
        else if (strcasecmp(curr->data.status, "In Progress") == 0) progress++;
        else if (strcasecmp(curr->data.status, "Resolved") == 0) resolved++;

        if (strcasecmp(curr->data.category, "Laboratory") == 0) lab++;
        else if (strcasecmp(curr->data.category, "Classroom") == 0) cls++;
        else if (strcasecmp(curr->data.category, "Hostel") == 0) hst++;
        else if (strcasecmp(curr->data.category, "Library") == 0) lib++;
        else if (strcasecmp(curr->data.category, "Sports") == 0) spt++;

        printf("%-8s | %-11.11s | %-20.20s | %-13.13s | %-14.14s | %-7.7s | %-5d | %-11.11s\n",
               curr->data.id, curr->data.student, curr->data.title,
               curr->data.location, curr->data.handler,
               curr->data.priority, curr->data.upvotes, curr->data.status);
        curr = curr->next;
    }
    printf("-----------------------------------------------------------------------------------------------------------------------------\n");
    printf("Summary: Total=%d | High=%d | Open=%d | In Progress=%d | Resolved=%d\n",
           total, high, open, progress, resolved);
    printf("Campus Hotspots: Lab=%d | Classroom=%d | Hostel=%d | Library=%d | Sports=%d\n",
           lab, cls, hst, lib, spt);
}

void searchComplaint(void) {
    if (head == NULL) {
        printf("\nNo complaints available to search.\n");
        return;
    }

    int mode;
    printf("\nSearch by:\n1. Complaint ID (e.g., CMP-101)\n2. Status (Pending / In Progress / Resolved / Reopened)\nEnter choice: ");
    if (scanf("%d", &mode) != 1) {
        clearInputBuffer();
        printf("Invalid choice.\n");
        return;
    }
    clearInputBuffer();

    char query[64];
    printf(mode == 1 ? "Enter Complaint ID: " : "Enter Status: ");
    fgets(query, sizeof(query), stdin);
    trimNewline(query);

    Node *curr = head;
    int found = 0;
    printf("\n--- Search Results ---\n");
    while (curr != NULL) {
        int matched = (mode == 1)
                          ? (strcasecmp(curr->data.id, query) == 0)
                          : (strcasecmp(curr->data.status, query) == 0);
        if (matched) {
            printf("ID: %s | Student: %s | Title: %s | Location: %s | Handler: %s | Prio: %s | Votes: %d | Status: %s",
                   curr->data.id, curr->data.student, curr->data.title, curr->data.location,
                   curr->data.handler, curr->data.priority, curr->data.upvotes, curr->data.status);
            if (curr->data.resolutionNote[0] != '\0') {
                printf(" | Note: %s", curr->data.resolutionNote);
            }
            printf("\n");
            found = 1;
        }
        curr = curr->next;
    }

    if (!found) {
        printf("No matching complaint found for '%s'.\n", query);
    }
}

void upvoteComplaint(void) {
    if (head == NULL) {
        printf("\nNo complaints available to upvote.\n");
        return;
    }

    char targetId[32];
    printf("Enter Complaint ID to Upvote (e.g., CMP-101): ");
    fgets(targetId, sizeof(targetId), stdin);
    trimNewline(targetId);

    Node *curr = head;
    while (curr != NULL) {
        if (strcasecmp(curr->data.id, targetId) == 0) {
            pushUndo("UPDATE", curr->data);
            curr->data.upvotes++;
            reSortList();
            saveComplaintsToJSON();
            printf("\n[UPVOTED] %s now has %d upvote(s) and re-ranked!\n",
                   curr->data.id, curr->data.upvotes);
            return;
        }
        curr = curr->next;
    }
    printf("Complaint ID '%s' not found.\n", targetId);
}

void updateComplaintStatus(void) {
    if (head == NULL) {
        printf("\nNo complaints available to update.\n");
        return;
    }

    char targetId[32];
    printf("Enter Complaint ID to update (e.g., CMP-101): ");
    fgets(targetId, sizeof(targetId), stdin);
    trimNewline(targetId);

    Node *curr = head;
    while (curr != NULL) {
        if (strcasecmp(curr->data.id, targetId) == 0) {
            int sChoice;
            printf("Current Status: %s | Log: %s\n", curr->data.status, curr->data.history);
            printf("Select New Status:\n1. Pending\n2. In Progress\n3. Resolved\n4. Reopened\nEnter choice: ");
            if (scanf("%d", &sChoice) != 1) {
                clearInputBuffer();
                printf("Invalid input.\n");
                return;
            }
            clearInputBuffer();

            const char *nextStat = NULL;
            if (sChoice == 1) nextStat = "Pending";
            else if (sChoice == 2) nextStat = "In Progress";
            else if (sChoice == 3) nextStat = "Resolved";
            else if (sChoice == 4) nextStat = "Reopened";
            else {
                printf("Invalid status option.\n");
                return;
            }

            pushUndo("UPDATE", curr->data);
            strcpy(curr->data.status, nextStat);

            if (sChoice == 3) {
                printf("Enter Resolution Proof Note (optional, press Enter to skip): ");
                fgets(curr->data.resolutionNote, sizeof(curr->data.resolutionNote), stdin);
                trimNewline(curr->data.resolutionNote);
            }

            char appendBuf[120];
            snprintf(appendBuf, sizeof(appendBuf), " -> %s", nextStat);
            if (strlen(curr->data.history) + strlen(appendBuf) + 1 < sizeof(curr->data.history)) {
                strcat(curr->data.history, appendBuf);
            }

            saveComplaintsToJSON();
            printf("\n[UPDATED] %s is now '%s' (saved to %s).\n",
                   curr->data.id, curr->data.status, JSON_FILE);
            return;
        }
        curr = curr->next;
    }

    printf("Complaint ID '%s' not found.\n", targetId);
}

void undoLastAction(void) {
    if (undoTop == NULL) {
        printf("\n[Undo Stack] Nothing to undo.\n");
        return;
    }

    UndoNode *top = undoTop;
    undoTop = undoTop->next;

    if (strcmp(top->actionType, "ADD") == 0) {
        Node *curr = head, *prev = NULL;
        while (curr != NULL) {
            if (strcasecmp(curr->data.id, top->snapshot.id) == 0) {
                if (prev == NULL) head = curr->next;
                else prev->next = curr->next;
                free(curr);
                printf("\n[UNDO] Removed newly added complaint %s.\n", top->snapshot.id);
                break;
            }
            prev = curr;
            curr = curr->next;
        }
    } else {
        Node *curr = head;
        while (curr != NULL) {
            if (strcasecmp(curr->data.id, top->snapshot.id) == 0) {
                curr->data = top->snapshot;
                reSortList();
                printf("\n[UNDO] Restored previous state of %s (%s).\n",
                       curr->data.id, curr->data.status);
                break;
            }
            curr = curr->next;
        }
    }

    free(top);
    saveComplaintsToJSON();
}

void freeAll(void) {
    while (head != NULL) {
        Node *tmp = head;
        head = head->next;
        free(tmp);
    }
    while (undoTop != NULL) {
        UndoNode *u = undoTop;
        undoTop = undoTop->next;
        free(u);
    }
}

int main(void) {
    loadComplaintsFromJSON();
    saveComplaintsToJSON();

    int choice;
    while (1) {
        printf("\n===== CAMPUSCARE DSA SYSTEM (C) =====\n");
        printf("1. Add complaint (Smart Category + Duplicate Check)\n");
        printf("2. Display Complaints, Summary & Hotspots\n");
        printf("3. Search Complaint\n");
        printf("4. Upvote Complaint ('Me Too' Priority Boost)\n");
        printf("5. Update Complaint Status (+ Resolution Note)\n");
        printf("6. Undo Last Action (DSA Stack Rollback)\n");
        printf("7. Exit & Save JSON\n");
        printf("\nEnter your choice: ");

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("Please enter a valid number (1-7).\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: addComplaint(); break;
            case 2: displayComplaints(); break;
            case 3: searchComplaint(); break;
            case 4: upvoteComplaint(); break;
            case 5: updateComplaintStatus(); break;
            case 6: undoLastAction(); break;
            case 7:
                saveComplaintsToJSON();
                freeAll();
                printf("Exiting CampusCare...\n");
                return 0;
            default:
                printf("Invalid choice! Pick 1 to 7.\n");
        }
    }
}