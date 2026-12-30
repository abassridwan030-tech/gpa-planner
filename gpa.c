#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_COURSES 100
#define NAME_LEN 50
#define DATA_FILE "courses.txt"

typedef struct {
    char name[NAME_LEN];
    int credits;
    char grade[3];
} Course;

/* Change these to match your university's grading scale */
typedef struct { const char *letter; double points; } Grade;

static const Grade SCALE[] = {
    {"A", 4.0}, {"A-", 3.7}, {"B+", 3.3}, {"B", 3.0}, {"B-", 2.7},
    {"C+", 2.3}, {"C", 2.0}, {"C-", 1.7}, {"D+", 1.3}, {"D", 1.0}, {"F", 0.0}
};
#define SCALE_SIZE (sizeof SCALE / sizeof SCALE[0])
#define MAX_POINTS 4.0

static Course courses[MAX_COURSES];
static int count = 0;

/* ---------- input helpers ---------- */

static void read_line(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, size, stdin)) {
        printf("\nInput closed.\n");
        exit(0);
    }
    if (!strchr(buf, '\n')) {           /* discard the rest of a long line */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    buf[strcspn(buf, "\n")] = '\0';
}

static int read_int(const char *prompt, int min, int max) {
    char buf[64], extra;
    int value;
    for (;;) {
        read_line(prompt, buf, sizeof buf);
        if (sscanf(buf, "%d %c", &value, &extra) == 1 && value >= min && value <= max)
            return value;
        printf("Enter a whole number from %d to %d.\n", min, max);
    }
}

static double read_double(const char *prompt, double min, double max) {
    char buf[64], extra;
    double value;
    for (;;) {
        read_line(prompt, buf, sizeof buf);
        if (sscanf(buf, "%lf %c", &value, &extra) == 1 && value >= min && value <= max)
            return value;
        printf("Enter a number from %.2f to %.2f.\n", min, max);
    }
}

/* ---------- grades ---------- */

static double points_for(const char *grade) {
    for (size_t i = 0; i < SCALE_SIZE; i++)
        if (strcmp(SCALE[i].letter, grade) == 0)
            return SCALE[i].points;
    return -1.0;
}

static void read_grade(char *grade) {
    char buf[16];
    for (;;) {
        read_line("Grade (A, A-, B+ ... F): ", buf, sizeof buf);
        for (char *p = buf; *p; p++)
            *p = (char)toupper((unsigned char)*p);
        if (points_for(buf) >= 0) {
            strcpy(grade, buf);
            return;
        }
        printf("Unknown grade.\n");
    }
}

static int total_credits(void) {
    int total = 0;
    for (int i = 0; i < count; i++)
        total += courses[i].credits;
    return total;
}

static double gpa(void) {
    double sum = 0;
    for (int i = 0; i < count; i++)
        sum += points_for(courses[i].grade) * courses[i].credits;
    int credits = total_credits();
    return credits ? sum / credits : 0.0;
}

/* ---------- file handling ---------- */

static void save(void) {
    FILE *f = fopen(DATA_FILE, "w");
    if (!f) {
        printf("Could not save.\n");
        return;
    }
    for (int i = 0; i < count; i++)
        fprintf(f, "%s|%d|%s\n", courses[i].name, courses[i].credits, courses[i].grade);
    fclose(f);
}

static void load(void) {
    FILE *f = fopen(DATA_FILE, "r");
    if (!f)
        return;
    char line[128];
    Course c;
    while (count < MAX_COURSES && fgets(line, sizeof line, f)) {
        if (sscanf(line, "%49[^|]|%d|%2s", c.name, &c.credits, c.grade) == 3
            && c.credits > 0 && points_for(c.grade) >= 0)
            courses[count++] = c;
    }
    fclose(f);
}

/* ---------- menu actions ---------- */

static void enter_course(Course *c) {
    for (;;) {
        read_line("Course name: ", c->name, NAME_LEN);
        if (c->name[0] && !strchr(c->name, '|'))
            break;
        printf("Name can't be empty or contain '|'.\n");
    }
    c->credits = read_int("Credit hours (1-12): ", 1, 12);
    read_grade(c->grade);
}

static void list_courses(void) {
    if (count == 0) {
        printf("No courses yet.\n");
        return;
    }
    for (int i = 0; i < count; i++)
        printf("%d. %s | %d credits | %s\n", i + 1,
               courses[i].name, courses[i].credits, courses[i].grade);
    printf("Cumulative GPA: %.2f (%d credits)\n", gpa(), total_credits());
}

static void add_course(void) {
    if (count == MAX_COURSES) {
        printf("Course list is full.\n");
        return;
    }
    enter_course(&courses[count++]);
    save();
}

static void edit_course(void) {
    list_courses();
    if (count == 0)
        return;
    int n = read_int("Number to edit (0 to cancel): ", 0, count);
    if (n) {
        enter_course(&courses[n - 1]);
        save();
    }
}

static void delete_course(void) {
    list_courses();
    if (count == 0)
        return;
    int n = read_int("Number to delete (0 to cancel): ", 0, count);
    if (n) {
        for (int i = n - 1; i < count - 1; i++)
            courses[i] = courses[i + 1];
        count--;
        save();
    }
}

static void plan_target(void) {
    double target = read_double("Target GPA: ", 0, MAX_POINTS);
    int remaining = read_int("Remaining credits: ", 1, 300);
    int done = total_credits();
    double needed = (target * (done + remaining) - gpa() * done) / remaining;

    if (needed > MAX_POINTS)
        printf("Not reachable: you would need %.2f.\n", needed);
    else if (needed <= 0)
        printf("You will reach it whatever grades you get.\n");
    else
        printf("You need an average of %.2f.\n", needed);
}

int main(void) {
    load();
    for (;;) {
        printf("\n1.Add 2.List 3.Edit 4.Delete 5.Target 0.Exit\n");
        switch (read_int("Choice: ", 0, 5)) {
            case 1: add_course(); break;
            case 2: list_courses(); break;
            case 3: edit_course(); break;
            case 4: delete_course(); break;
            case 5: plan_target(); break;
            case 0: return 0;
        }
    }
}