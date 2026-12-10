#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../sqlite/sqlite3.h"

struct student
{
    long long sid;
    char name[50];
    char course[20];
    int sem;
    char sec[10];
};


/* Save student details in the same SQLite database used by the Flask application. */
int save_student_record(const struct student *s)
{
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    const char *paths[] = {
        "../Database/smart_student.db",
        "../../../Database/smart_student.db",
        "../../Database/smart_student.db",
        "Database/smart_student.db"
    };
    const char *sql =
        "INSERT INTO student (sid, name, course, sem, sec) VALUES (?, ?, ?, ?, ?) "
        "ON CONFLICT(sid) DO UPDATE SET name=excluded.name, course=excluded.course, "
        "sem=excluded.sem, sec=excluded.sec;";
    int i, rc = SQLITE_CANTOPEN;
    sqlite3_stmt *check = NULL;

    for(i = 0; i < 4; i++)
    {
        db = NULL;
        rc = sqlite3_open_v2(paths[i], &db, SQLITE_OPEN_READWRITE, NULL);
        if(rc == SQLITE_OK)
        {
            rc = sqlite3_prepare_v2(db,
                "SELECT 1 FROM sqlite_master WHERE type='table' AND name='student'",
                -1, &check, NULL);
            if(rc == SQLITE_OK && sqlite3_step(check) == SQLITE_ROW)
            {
                sqlite3_finalize(check);
                check = NULL;
                break;
            }
            if(check) sqlite3_finalize(check);
            check = NULL;
            sqlite3_close(db);
            db = NULL;
        }
    }

    if(rc != SQLITE_OK || db == NULL)
    {
        fprintf(stderr, "Could not locate the project's existing Database/smart_student.db file.\n");
        if(db) sqlite3_close(db);
        return 0;
    }

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if(rc == SQLITE_OK)
    {
        sqlite3_bind_int64(stmt, 1, (sqlite3_int64)s->sid);
        sqlite3_bind_text(stmt, 2, s->name, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, s->course, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 4, s->sem);
        sqlite3_bind_text(stmt, 5, s->sec, -1, SQLITE_TRANSIENT);
        rc = sqlite3_step(stmt);
    }
    if(stmt) sqlite3_finalize(stmt);
    if(rc != SQLITE_DONE)
    {
        fprintf(stderr, "Could not save student record: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return 0;
    }
    sqlite3_close(db);
    return 1;
}



struct subject
{
    int subid;
    char subname[50];
    float marks;
};


int save_subject_record(long long sid, const struct subject *subject_record)
{
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    const char *paths[] = {
        "../Database/smart_student.db",
        "../../../Database/smart_student.db",
        "../../Database/smart_student.db",
        "Database/smart_student.db"
    };
    const char *sql =
        "INSERT INTO subject (sid, subid, subname, marks) VALUES (?, ?, ?, ?) "
        "ON CONFLICT(sid, subid) DO UPDATE SET "
        "subname=excluded.subname, marks=excluded.marks;";
    int i, rc = SQLITE_CANTOPEN;
    sqlite3_stmt *check = NULL;

    for(i = 0; i < 4; i++)
    {
        db = NULL;
        rc = sqlite3_open_v2(paths[i], &db, SQLITE_OPEN_READWRITE, NULL);
        if(rc == SQLITE_OK)
        {
            rc = sqlite3_prepare_v2(db,
                "SELECT 1 FROM sqlite_master WHERE type='table' AND name='subject'",
                -1, &check, NULL);
            if(rc == SQLITE_OK && sqlite3_step(check) == SQLITE_ROW)
            {
                sqlite3_finalize(check);
                check = NULL;
                break;
            }
            if(check) sqlite3_finalize(check);
            check = NULL;
            sqlite3_close(db);
            db = NULL;
        }
    }

    if(rc != SQLITE_OK || db == NULL)
    {
        fprintf(stderr, "Could not locate the project's subject table in smart_student.db.\n");
        if(db) sqlite3_close(db);
        return 0;
    }

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if(rc == SQLITE_OK)
    {
        sqlite3_bind_int64(stmt, 1, (sqlite3_int64)sid);
        sqlite3_bind_int(stmt, 2, subject_record->subid);
        sqlite3_bind_text(stmt, 3, subject_record->subname, -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 4, subject_record->marks);
        rc = sqlite3_step(stmt);
    }
    if(stmt) sqlite3_finalize(stmt);
    if(rc != SQLITE_DONE)
    {
        fprintf(stderr, "Could not save subject record: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return 0;
    }
    sqlite3_close(db);
    return 1;
}


struct assignment
{   long long sid;
    int assignment_id;
    char subject[50];
    char title[100];
    int deadline;
    int difficulty;
    char status[20];
int priority;
    struct assignment *next;
};

struct topic
{
    int topic_id;
    char subject[50];
    char topic_name[100];
    int status;
};

struct topic topics[50];
int topiccount = 0;
int graph[50][50] = {0};

void loadtopics()
{
    topics[0].topic_id = 1;
    strcpy(topics[0].subject, "Data Structure");
    strcpy(topics[0].topic_name, "Basic Terminology");
    topics[0].status = 0;

    topics[1].topic_id = 2;
    strcpy(topics[1].subject, "Data Structure");
    strcpy(topics[1].topic_name, "Pointers and Dynamic Memory Allocation");
    topics[1].status = 0;

    topics[2].topic_id = 3;
    strcpy(topics[2].subject, "Data Structure");
    strcpy(topics[2].topic_name, "Arrays");
    topics[2].status = 0;

    topics[3].topic_id = 4;
    strcpy(topics[3].subject, "Data Structure");
    strcpy(topics[3].topic_name, "Functions and Recursion");
    topics[3].status = 0;

    topics[4].topic_id = 5;
    strcpy(topics[4].subject, "Data Structure");
    strcpy(topics[4].topic_name, "Structures");
    topics[4].status = 0;

    topics[5].topic_id = 6;
    strcpy(topics[5].subject, "Data Structure");
    strcpy(topics[5].topic_name, "Stacks");
    topics[5].status = 0;

    topics[6].topic_id = 7;
    strcpy(topics[6].subject, "Data Structure");
    strcpy(topics[6].topic_name, "Queues");
    topics[6].status = 0;

    topics[7].topic_id = 8;
    strcpy(topics[7].subject, "Data Structure");
    strcpy(topics[7].topic_name, "Linked Lists");
    topics[7].status = 0;

    topics[8].topic_id = 9;
    strcpy(topics[8].subject, "Data Structure");
    strcpy(topics[8].topic_name, "Searching and Sorting");
    topics[8].status = 0;

    topics[9].topic_id = 10;
    strcpy(topics[9].subject, "Data Structure");
    strcpy(topics[9].topic_name, "Trees");
    topics[9].status = 0;

    topics[10].topic_id = 11;
strcpy(topics[10].subject, "Digital Logic Design");
strcpy(topics[10].topic_name, "Binary Numbers and Codes");
topics[10].status = 0;

topics[11].topic_id = 12;
strcpy(topics[11].subject, "Digital Logic Design");
strcpy(topics[11].topic_name, "Logic Gates and Boolean Algebra");
topics[11].status = 0;

topics[12].topic_id = 13;
strcpy(topics[12].subject, "Digital Logic Design");
strcpy(topics[12].topic_name, "Boolean Simplification and K-Maps");
topics[12].status = 0;

topics[13].topic_id = 14;
strcpy(topics[13].subject, "Digital Logic Design");
strcpy(topics[13].topic_name, "Adders, Subtractors and Code Converters");
topics[13].status = 0;

topics[14].topic_id = 15;
strcpy(topics[14].subject, "Digital Logic Design");
strcpy(topics[14].topic_name, "Multiplexers, Demultiplexers, Encoders and Decoders");
topics[14].status = 0;

topics[15].topic_id = 16;
strcpy(topics[15].subject, "Digital Logic Design");
strcpy(topics[15].topic_name, "Flip-Flops and Latches");
topics[15].status = 0;

topics[16].topic_id = 17;
strcpy(topics[16].subject, "Digital Logic Design");
strcpy(topics[16].topic_name, "Registers and Counters");
topics[16].status = 0;

topics[17].topic_id = 18;
strcpy(topics[17].subject, "Digital Logic Design");
strcpy(topics[17].topic_name, "RAM and ROM");
topics[17].status = 0;

topics[18].topic_id = 19;
strcpy(topics[18].subject, "Digital Logic Design");
strcpy(topics[18].topic_name, "PLA");
topics[18].status = 0;

  topics[19].topic_id = 20;
strcpy(topics[19].subject, "Foundations of Artificial Intelligence");
strcpy(topics[19].topic_name, "Introduction to AI");
topics[19].status = 0;

topics[20].topic_id = 21;
strcpy(topics[20].subject, "Foundations of Artificial Intelligence");
strcpy(topics[20].topic_name, "Intelligent Agents");
topics[20].status = 0;

topics[21].topic_id = 22;
strcpy(topics[21].subject, "Foundations of Artificial Intelligence");
strcpy(topics[21].topic_name, "Problem Solving and Search");
topics[21].status = 0;

topics[22].topic_id = 23;
strcpy(topics[22].subject, "Foundations of Artificial Intelligence");
strcpy(topics[22].topic_name, "bfs, dfs and Adversarial Search");
topics[22].status = 0;

topics[23].topic_id = 24;
strcpy(topics[23].subject, "Foundations of Artificial Intelligence");
strcpy(topics[23].topic_name, "Informed Search and A*");
topics[23].status = 0;

topics[24].topic_id = 25;
strcpy(topics[24].subject, "Foundations of Artificial Intelligence");
strcpy(topics[24].topic_name, "Heuristics and Optimization");
topics[24].status = 0;

topics[25].topic_id = 26;
strcpy(topics[25].subject, "Foundations of Artificial Intelligence");
strcpy(topics[25].topic_name, "Genetic Algorithm and Swarm Intelligence");
topics[25].status = 0;

topics[26].topic_id = 27;
strcpy(topics[26].subject, "Foundations of Artificial Intelligence");
strcpy(topics[26].topic_name, "Knowledge Representation");
topics[26].status = 0;

topics[27].topic_id = 28;
strcpy(topics[27].subject, "Foundations of Artificial Intelligence");
strcpy(topics[27].topic_name, "Logic and Reasoning");
topics[27].status = 0;

topics[28].topic_id = 29;
strcpy(topics[28].subject, "Foundations of Artificial Intelligence");
strcpy(topics[28].topic_name, "Probabilistic Reasoning and Bayesian Networks");
topics[28].status = 0;

topics[29].topic_id = 30;
strcpy(topics[29].subject, "Introduction to DBMS");
strcpy(topics[29].topic_name, "DBMS Basics and Architecture");
topics[29].status = 0;

topics[30].topic_id = 31;
strcpy(topics[30].subject, "Introduction to DBMS");
strcpy(topics[30].topic_name, "ER Model and Database Design");
topics[30].status = 0;

topics[31].topic_id = 32;
strcpy(topics[31].subject, "Introduction to DBMS");
strcpy(topics[31].topic_name, "Relational Model and Constraints");
topics[31].status = 0;

topics[32].topic_id = 33;
strcpy(topics[32].subject, "Introduction to DBMS");
strcpy(topics[32].topic_name, "SQL and Database Queries");
topics[32].status = 0;

topics[33].topic_id = 34;
strcpy(topics[33].subject, "Introduction to DBMS");
strcpy(topics[33].topic_name, "Functional Dependencies and Normalization");
topics[33].status = 0;

topics[34].topic_id = 35;
strcpy(topics[34].subject, "Introduction to DBMS");
strcpy(topics[34].topic_name, "Transactions and Concurrency");
topics[34].status = 0;

topics[35].topic_id = 36;
strcpy(topics[35].subject, "Introduction to DBMS");
strcpy(topics[35].topic_name, "Deadlocks and Recovery");
topics[35].status = 0;

topiccount = 36;
}
void createtopicgraph()
{
    graph[0][1] = 1;
    graph[1][2] = 1;
    graph[2][3] = 1;
    graph[3][4] = 1;
    graph[4][5] = 1;
    graph[4][6] = 1;
    graph[4][7] = 1;
    graph[7][8] = 1;
    graph[7][9] = 1;
    graph[10][11] = 1;
graph[11][12] = 1;
graph[12][13] = 1;
graph[13][14] = 1;
graph[14][15] = 1;
graph[15][16] = 1;
graph[16][17] = 1;
graph[17][18] = 1;
graph[19][20] = 1;
graph[20][21] = 1;
graph[21][22] = 1;
graph[22][23] = 1;
graph[23][24] = 1;
graph[24][25] = 1;
graph[25][26] = 1;
graph[26][27] = 1;
graph[27][28] = 1;
graph[29][30] = 1;
graph[30][31] = 1;
graph[31][32] = 1;
graph[32][33] = 1;
graph[33][34] = 1;
graph[34][35] = 1;
}

void displaytopicgraph()
{
    int i, j;

    printf("\n===== TOPIC DEPENDENCY GRAPH =====\n");

    for(i = 0; i < topiccount; i++)
    {
        printf("\n%s -> ", topics[i].topic_name);

        for(j = 0; j < topiccount; j++)
        {
            if(graph[i][j] == 1)
            {
                printf("%s, ", topics[j].topic_name);
            }
        }
    }
}

void bfs(int start)
{
    int visited[50] = {0};
    int queue[50];
    int front = 0, rear = 0;
    int current, i;

    visited[start] = 1;
    queue[rear] = start;
    rear++;

    printf("\n===== bfs STUDY PATH =====\n");

    while(front < rear)
    {
        current = queue[front];
        front++;

        printf("%s\n", topics[current].topic_name);

        for(i = 0; i < topiccount; i++)
        {
            if(graph[current][i] == 1 && visited[i] == 0)
            {
                visited[i] = 1;
                queue[rear] = i;
                rear++;
            }
        }
    }
}
void dfs(int current, int visited[])
{
    int i;

    visited[current] = 1;

    printf("%s\n", topics[current].topic_name);

    for(i = 0; i < topiccount; i++)
    {
        if(graph[current][i] == 1 && visited[i] == 0)
        {
            dfs(i, visited);
        }
    }
}

/* Machine-readable traversal modes used by the Flask backend.
   Each topic is printed on its own line so Python can return JSON. */
void dfs_api(int current, int visited[])
{
    int i;
    visited[current] = 1;
    puts(topics[current].topic_name);

    for(i = 0; i < topiccount; i++)
    {
        if(graph[current][i] == 1 && visited[i] == 0)
            dfs_api(i, visited);
    }
}

void bfs_api(int start)
{
    int visited[50] = {0};
    int queue[50];
    int front = 0, rear = 0, current, i;

    visited[start] = 1;
    queue[rear++] = start;

    while(front < rear)
    {
        current = queue[front++];
        puts(topics[current].topic_name);

        for(i = 0; i < topiccount; i++)
        {
            if(graph[current][i] == 1 && visited[i] == 0)
            {
                visited[i] = 1;
                queue[rear++] = i;
            }
        }
    }
}
void marktopiccompleted()
{
    int id;
    int i;

    printf("\nenter topic ID to mark as completed: ");
    scanf("%d", &id);

    for(i = 0; i < topiccount; i++)
    {
        if(topics[i].topic_id == id)
        {
            topics[i].status = 1;

            printf("\ntopic marked as completed!\n");
            printf("topic: %s\n", topics[i].topic_name);

            return;
        }
    }

    printf("\ninvalid topic ID.\n");
}

void checkprerequisite()
{
    int id;
    int i;

    printf("\nenter topic ID to check prerequisite: ");
    scanf("%d", &id);

    if(id < 1 || id > topiccount)
    {
        printf("\ninvalid topic ID.\n");
        return;
    }

    id = id - 1;

    printf("\n===== PREREQUISITE CHECK =====\n");
    printf("topic: %s\n", topics[id].topic_name);

    for(i = 0; i < topiccount; i++)
    {
        if(graph[i][id] == 1)
        {
            printf("Prerequisite: %s\n", topics[i].topic_name);

            if(topics[i].status == 1)
            {
                printf("Status: Completed\n");
            }
            else
            {
                printf("Status: Not Completed - Study this first!\n");
            }
        }
    }
}
void suggestnexttopic()
{
    int id;
    int i;
    int found = 0;

    printf("\nenter completed topic ID: ");
    scanf("%d", &id);

    if(id < 1 || id > topiccount)
    {
        printf("\ninvalid topic ID.\n");
        return;
    }

    id = id - 1;

    printf("\n===== SUGGESTED NEXT TOPICS =====\n");

    for(i = 0; i < topiccount; i++)
    {
        if(graph[id][i] == 1 && topics[i].status == 0)
        {
            printf("Study next: %s\n", topics[i].topic_name);
            found = 1;
        }
    }

    if(found == 0)
    {
        printf("No new topic suggested from this topic.\n");
    }
}
void studyrecommendation()
{
    int i, j;
    int found = 0;

    printf("\n===== STUDY RECOMMENDATIONS =====\n");

    for(i = 0; i < topiccount; i++)
    {
        if(topics[i].status == 0)
        {
            for(j = 0; j < topiccount; j++)
            {
                if(graph[j][i] == 1 && topics[j].status == 0)
                {
                    printf("Study first: %s\n", topics[j].topic_name);
                    printf("Then study: %s\n\n", topics[i].topic_name);

                    found = 1;
                    break;
                }
            }
        }
    }

    if(found == 0)
    {
        printf("No prerequisite-based recommendation available.\n");
    }
}

void displaysubjecttopics()
{
    int choice;
    int i;
    int found = 0;

    printf("\n===== SELECT SUBJECT =====\n");
    printf("1. Data Structure\n");
    printf("2. Digital Logic Design\n");
    printf("3. Foundations of Artificial Intelligence\n");
    printf("4. Introduction to DBMS\n");

    printf("\nenter your choice: ");
    scanf("%d", &choice);

    printf("\n===== SUBJECT TOPICS =====\n");

    for(i = 0; i < topiccount; i++)
    {
        if((choice == 1 && strcmp(topics[i].subject, "Data Structure") == 0) ||
           (choice == 2 && strcmp(topics[i].subject, "Digital Logic Design") == 0) ||
           (choice == 3 && strcmp(topics[i].subject, "Foundations of Artificial Intelligence") == 0) ||
           (choice == 4 && strcmp(topics[i].subject, "Introduction to DBMS") == 0))
        {
            printf("\ntopic ID : %d\n", topics[i].topic_id);
            printf("topic    : %s\n", topics[i].topic_name);

            if(topics[i].status == 1)
                printf("Status   : Completed\n");
            else
                printf("Status   : Not Completed\n");

            found = 1;
        }
    }

    if(found == 0)
    {
        printf("\ninvalid subject choice.\n");
    }
}
void displaytopics()
{
    int i;

    printf("\n===== 3RD SEMESTER DATA STRUCTURE TOPICS =====\n");

    for(i = 0; i < topiccount; i++)
    {
        printf("\ntopic ID : %d\n", topics[i].topic_id);
        printf("Subject  : %s\n", topics[i].subject);
        printf("topic    : %s\n", topics[i].topic_name);

        if(topics[i].status == 1)
        {
            printf("Status   : Completed\n");
        }
        else
        {
            printf("Status   : Not Completed\n");
        }
    }
}
struct assignment *head = NULL;

struct assignment *queue[10];

int front = -1;
int rear = -1;

char studystack[10][50];
int top = -1;
struct assignment *priorityqueue[10];

int pfront = -1;
int prear = -1;

void enqueue(struct assignment *assignment);
void calculatepriority(struct assignment *assignment);
void priorityenqueue(struct assignment *assignment);
void prioritydequeue();
void sortsubjects(struct subject sub[], int n)
{
    int i, j;

    for(i = 0; i < n - 1; i++)
    {
        for(j = 0; j < n - i - 1; j++)
        {
            if(sub[j].marks < sub[j + 1].marks)
            {
                struct subject temp;

                temp = sub[j];
                sub[j] = sub[j + 1];
                sub[j + 1] = temp;
            }
        }
    }
}

void searchsubject(struct subject sub[], int n)
{
    char search[50];
    int i, found = 0;

    printf("\nenter subject to search: ");
    scanf(" %[^\n]", search);

    for(i = 0; i < n; i++)
    {
        if(strcmp(search, sub[i].subname) == 0)
        {
            printf("\nsubject Found!\n");
            printf("Subject: %s\n", sub[i].subname);
            printf("Marks: %.2f\n", sub[i].marks);

            found = 1;
            break;
        }
    }

    if(found == 0)
    {
        printf("\nsubject not found.\n");
    }
}

void weaksubjects(struct subject sub[], int n)
{
    int i;

    printf("\n===== SUBJECTS NEEDING ATTENTION =====\n");

    for(i = 0; i < n; i++)
    {
        if(sub[i].marks < 50)
        {
            printf("%s - %.2f marks\n", sub[i].subname, sub[i].marks);
            printf("Priority: HIGH\n");
        }
        else if(sub[i].marks <= 70)
        {
            printf("%s - %.2f marks\n", sub[i].subname, sub[i].marks);
            printf("Priority: MEDIUM\n");
        }
    }
}

void performancesummary(struct subject sub[], int n, float average)
{
    int i;
    int highindex = 0, lowindex = 0;
    float highest, lowest;

    highest = sub[0].marks;
    lowest = sub[0].marks;

    for(i = 1; i < n; i++)
    {
        if(sub[i].marks > highest)
        {
            highest = sub[i].marks;
            highindex = i;
        }

        if(sub[i].marks < lowest)
        {
            lowest = sub[i].marks;
            lowindex = i;
        }
    }

    printf("\n===== PERFORMANCE SUMMARY =====\n");

    printf("Average Marks : %.2f\n", average);
    printf("Highest Marks : %.2f\n", highest);
    printf("Strongest Subject : %s\n", sub[highindex].subname);
    printf("Lowest Marks : %.2f\n", lowest);
    printf("Weakest Subject : %s\n", sub[lowindex].subname);
}

void addassignment()
{
    struct assignment *newnode;

    newnode = (struct assignment*)malloc(sizeof(struct assignment));

    printf("\nenter assignment ID: ");
    scanf("%d", &newnode->assignment_id);

    printf("Enter Subject: ");
    scanf(" %[^\n]", newnode->subject);

    printf("Enter assignment Title: ");
    scanf(" %[^\n]", newnode->title);

    printf("Enter Deadline (days left): ");
    scanf("%d", &newnode->deadline);
calculatepriority(newnode);
    printf("Enter Difficulty (1-5): ");
    scanf("%d", &newnode->difficulty);

    printf("Enter Status (Pending/Completed): ");
    scanf(" %[^\n]", newnode->status);

   newnode->next = head;
head = newnode;
enqueue(newnode);
priorityenqueue(newnode);
printf("\nassignment added successfully!\n");


}

void displayassignments()
{
    struct assignment *temp;

    temp = head;

    printf("\n===== ASSIGNMENT LIST =====\n");

    if(temp == NULL)
    {
        printf("No assignments available.\n");
        return;
    }

    while(temp != NULL)
    {
        printf("\nassignment ID : %d\n", temp->assignment_id);
        printf("Subject       : %s\n", temp->subject);
        printf("Title         : %s\n", temp->title);
        printf("Deadline      : %d days\n", temp->deadline);
        printf("Difficulty    : %d/5\n", temp->difficulty);
        printf("Status        : %s\n", temp->status);

        temp = temp->next;
    }
}

void enqueue(struct assignment *assignment)
{
    if(rear == 9)
    {
        printf("\nqueue is full.\n");
        return;
    }

    if(front == -1)
    {
        front = 0;
    }

    rear++;
    queue[rear] = assignment;

    printf("\nassignment added to pending queue.\n");
}

void dequeue()
{
    if(front == -1 || front > rear)
    {
        printf("\nqueue is empty.\n");
        return;
    }

    printf("\nprocessing assignment ID: %d\n",
           queue[front]->assignment_id);

    front++;

    if(front > rear)
    {
        front = -1;
        rear = -1;
    }
}

void calculatepriority(struct assignment *assignment)
{
    if(assignment->deadline <= 2)
    {
        assignment->priority = 1;
    }
    else if(assignment->deadline <= 5)
    {
        assignment->priority = 2;
    }
    else
    {
        assignment->priority = 3;
    }
}

void priorityenqueue(struct assignment *assignment)
{
    int i;

    if(prear == 9)
    {
        printf("\npriority Queue is full.\n");
        return;
    }

    if(pfront == -1)
    {
        pfront = 0;
    }

    prear++;

    i = prear;

    while(i > pfront &&
          priorityqueue[i - 1]->priority > assignment->priority)
    {
        priorityqueue[i] = priorityqueue[i - 1];
        i--;
    }

    priorityqueue[i] = assignment;

    printf("\nassignment added to priority queue.\n");
}

void prioritydequeue()
{
    int i;

    if(pfront == -1 || pfront > prear)
    {
        printf("\npriority Queue is empty.\n");
        return;
    }

    printf("\nprocessing Highest Priority assignment:\n");
    printf("assignment ID: %d\n",
           priorityqueue[pfront]->assignment_id);
    printf("Subject: %s\n",
           priorityqueue[pfront]->subject);
    printf("Title: %s\n",
           priorityqueue[pfront]->title);
    printf("Priority: %d\n",
           priorityqueue[pfront]->priority);

    for(i = pfront; i < prear; i++)
    {
        priorityqueue[i] = priorityqueue[i + 1];
    }

    prear--;

    if(prear < pfront)
    {
        pfront = -1;
        prear = -1;
    }
}

void pushtopic()
{
    if(top == 9)
    {
        printf("\nstudy History Stack is full.\n");
        return;
    }

    top++;

    printf("\nenter studied topic: ");
    scanf(" %[^\n]", studystack[top]);

    printf("topic added to study history.\n");
}

void poptopic()
{
    if(top == -1)
    {
        printf("\nno study history available.\n");
        return;
    }

    printf("\nrecently studied topic: %s\n", studystack[top]);

    top--;
}

void displaystudyhistory()
{
    int i;

    if(top == -1)
    {
        printf("\nno study history available.\n");
        return;
    }

    printf("\n===== RECENT STUDY HISTORY =====\n");

    for(i = top; i >= 0; i--)
    {
        printf("%s\n", studystack[i]);
    }
}
int main(int argc, char *argv[])
{
    loadtopics();
    createtopicgraph();

    /* Machine-readable topic catalogue and dependency edges for the live frontend graph. */
    if(argc == 2 && strcmp(argv[1], "--graph") == 0)
    {
        int i, j;
        for(i = 0; i < topiccount; i++)
            printf("NODE:%d|%s|%s\n", topics[i].topic_id, topics[i].subject, topics[i].topic_name);
        for(i = 0; i < topiccount; i++)
            for(j = 0; j < topiccount; j++)
                if(graph[i][j] == 1)
                    printf("EDGE:%d|%d\n", topics[i].topic_id, topics[j].topic_id);
        return 0;
    }

    /* Flask can also submit a student's pending assignments to the C priority queue. */
    if(argc == 2 && strcmp(argv[1], "--next-priority") == 0)
    {
        int count, i, id, priority_value;
        struct assignment *items[10];

        if(scanf("%d", &count) != 1 || count < 1 || count > 10)
        {
            fprintf(stderr, "Assignment count must be between 1 and 10.\n");
            return 2;
        }

        for(i = 0; i < count; i++)
        {
            items[i] = (struct assignment*)calloc(1, sizeof(struct assignment));
            if(items[i] == NULL || scanf("%d %d", &id, &priority_value) != 2)
            {
                fprintf(stderr, "Invalid assignment input.\n");
                return 2;
            }
            items[i]->assignment_id = id;
            items[i]->priority = priority_value;
            priorityenqueue(items[i]);
        }

        if(pfront >= 0 && pfront <= prear)
            printf("NEXT_ID: %d\n", priorityqueue[pfront]->assignment_id);

        for(i = 0; i < count; i++)
            free(items[i]);
        return 0;
    }

    /* FIFO queue mode, retained for the pending-assignment queue. */
    if(argc == 2 && strcmp(argv[1], "--next-fifo") == 0)
    {
        int count, i, id;
        struct assignment *items[10];

        if(scanf("%d", &count) != 1 || count < 1 || count > 10)
        {
            fprintf(stderr, "Assignment count must be between 1 and 10.\n");
            return 2;
        }

        for(i = 0; i < count; i++)
        {
            items[i] = (struct assignment*)calloc(1, sizeof(struct assignment));
            if(items[i] == NULL || scanf("%d", &id) != 1)
            {
                fprintf(stderr, "Invalid assignment input.\n");
                return 2;
            }
            items[i]->assignment_id = id;
            enqueue(items[i]);
        }

        if(front >= 0 && front <= rear)
            printf("NEXT_ID: %d\n", queue[front]->assignment_id);

        for(i = 0; i < count; i++)
            free(items[i]);
        return 0;
    }

    /* Flask calls these command-line modes for real C-based BFS/DFS. */
    if(argc == 3 && (strcmp(argv[1], "--bfs") == 0 || strcmp(argv[1], "--dfs") == 0))
    {
        int start = atoi(argv[2]);
        int visited[50] = {0};

        if(start < 1 || start > topiccount)
        {
            fprintf(stderr, "Invalid starting topic ID. Use 1-%d.\n", topiccount);
            return 2;
        }

        if(strcmp(argv[1], "--bfs") == 0)
            bfs_api(start - 1);
        else
            dfs_api(start - 1, visited);

        return 0;
    }

    /* Student-specific graph queries used by the web application. */
    if(argc == 3 && (strcmp(argv[1], "--prerequisites") == 0 || strcmp(argv[1], "--next-topics") == 0))
    {
        int topic_id = atoi(argv[2]);
        int status[50] = {0};
        int i;
        if(topic_id < 1 || topic_id > topiccount)
        {
            fprintf(stderr, "Invalid topic ID. Use 1-%d.\n", topiccount);
            return 2;
        }
        for(i = 0; i < topiccount; i++)
        {
            if(scanf("%d", &status[i]) != 1 || (status[i] != 0 && status[i] != 1))
            {
                fprintf(stderr, "Expected %d topic status values (0 or 1).\n", topiccount);
                return 2;
            }
            topics[i].status = status[i];
        }
        if(strcmp(argv[1], "--prerequisites") == 0)
        {
            for(i = 0; i < topiccount; i++)
                if(graph[i][topic_id - 1] == 1)
                    printf("PREREQ:%d:%d\n", i + 1, status[i]);
        }
        else
        {
            for(i = 0; i < topiccount; i++)
                if(graph[topic_id - 1][i] == 1 && status[i] == 0)
                    printf("NEXT:%d\n", i + 1);
        }
        return 0;
    }
    struct student s;
    struct subject sub[10];

    int n, i,choice;
    float total = 0, average;

    printf("===== SMART STUDENT ACADEMIC ASSISTANT =====\n\n");

    printf("Enter Student ID: ");
    scanf("%lld", &s.sid);

    printf("Enter Student Name: ");
    scanf(" %[^\n]", s.name);

    printf("Enter Course: ");
    scanf(" %[^\n]", s.course);

    printf("Enter Semester: ");
    scanf("%d", &s.sem);

    printf("Enter Section: ");
    scanf(" %[^\n]", s.sec);

    if(save_student_record(&s))
        printf("\nStudent profile saved to the shared academic database.\n");
    else
        printf("\nWarning: student profile could not be saved to the shared database.\n");

    printf("\nenter number of subjects: ");
    scanf("%d", &n);

    for(i = 0; i < n; i++)
    {
        printf("\nenter details for Subject %d\n", i + 1);

        printf("Enter Subject ID: ");
        scanf("%d", &sub[i].subid);

        printf("Enter Subject Name: ");
        scanf(" %[^\n]", sub[i].subname);

        printf("Enter Marks: ");
        scanf("%f", &sub[i].marks);

        if(!save_subject_record(s.sid, &sub[i]))
            printf("Warning: this subject could not be saved to the shared database.\n");

        total = total + sub[i].marks;
    }


    average = total / n;

 do
{
   printf("\n===== SMART STUDENT ACADEMIC ASSISTANT =====\n");

printf("\n----- ACADEMIC PERFORMANCE -----\n");
printf("1. View Academic Record\n");
printf("2. Search Subject\n");
printf("3. Sort Subjects by Marks\n");
printf("4. Check Weak Subjects\n");
printf("5. Performance Summary\n");

printf("\n----- ASSIGNMENT & STUDY HISTORY -----\n");
printf("6. Add assignment\n");
printf("7. Display Assignments\n");
printf("8. Process Next assignment\n");
printf("9. Process Highest Priority assignment\n");
printf("10. Add Studied topic\n");
printf("11. View Recent Study History\n");
printf("12. Remove Most Recent topic\n");

printf("\n----- STUDY TOPICS & GRAPH -----\n");
printf("14. Display Study Topics\n");
printf("15. Display topic Dependency Graph\n");
printf("16. Find Study Path using bfs\n");
printf("17. Find Study Path using dfs\n");
printf("18. Mark topic as Completed\n");
printf("19. Check topic Prerequisite\n");
printf("20. Suggest Next topic\n");
printf("21. Study Recommendations\n");
printf("22. View Topics by Subject\n");

printf("\n13. Exit\n");

printf("\nenter your choice: ");
scanf("%d", &choice);

    switch(choice)
    {
        case 1:
            printf("\n===== STUDENT ACADEMIC RECORD =====\n");

            printf("Student ID : %lld\n", s.sid);
            printf("Name       : %s\n", s.name);
            printf("Course     : %s\n", s.course);
            printf("Semester   : %d\n", s.sem);
            printf("Section    : %s\n", s.sec);

            printf("\nsubject Records:\n");

            for(i = 0; i < n; i++)
            {
                printf("Subject ID %d | %s - %.2f marks\n",
                       sub[i].subid,
                       sub[i].subname,
                       sub[i].marks);
            }
            break;

        case 2:
            searchsubject(sub, n);
            break;

        case 3:
            sortsubjects(sub, n);

            printf("\n===== SUBJECTS RANKED BY MARKS =====\n");

            for(i = 0; i < n; i++)
            {
                printf("Rank %d | Subject ID %d | %s - %.2f marks\n",
                       i + 1,
                       sub[i].subid,
                       sub[i].subname,
                       sub[i].marks);
            }
            break;

        case 4:
            weaksubjects(sub, n);
            break;

        case 5:
            performancesummary(sub, n, average);
            break;
           case 6:
           addassignment();
            break;
            case 7:
    displayassignments();
    break;
case 8:
    dequeue();
    break;
    case 9:
    prioritydequeue();
    break;
case 10:
    pushtopic();
    break;

case 11:
    displaystudyhistory();
    break;

case 12:
    poptopic();
    break;
        case 13:
            printf("\nthank you for using Smart Student Academic Assistant!\n");
            break;
            case 14:
    displaytopics();
    break;
    case 15:
    displaytopicgraph();
    break;
    case 16:
{
    int start;

    printf("\nenter starting topic ID (1-36): ");
    scanf("%d", &start);

    if(start >= 1 && start <= topiccount)
    {
        bfs(start - 1);
    }
    else
    {
        printf("\ninvalid topic ID.\n");
    }

    break;
}
case 17:
{
    int start;
    int visited[50] = {0};

    printf("\nenter starting topic ID (1-36): ");
    scanf("%d", &start);

    if(start >= 1 && start <= topiccount)
    {
        printf("\n===== dfs STUDY PATH =====\n");
        dfs(start - 1, visited);
    }
    else
    {
        printf("\ninvalid topic ID.\n");
    }

    break;
}
case 18:
    marktopiccompleted();
    break;
    case 19:
    checkprerequisite();
    break;
    case 20:
    suggestnexttopic();
    break;
    case 21:
    studyrecommendation();
    break;
    case 22:
    displaysubjecttopics();
    break;

        default:
            printf("\ninvalid choice. Please try again.\n");
    }

} while(choice != 13);

return 0;
}
