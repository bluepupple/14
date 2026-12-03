//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#define _CRT_SECURE_NO_WARNINGS     //allow scanf/fopen on Visual Studio

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;


//player information
typedef struct {
    char name[MAX_CHARNAME];
    int credit;             //accumulated credit
    int energy;             //current energy
    int position;           //current node index
    int flag_experiment;    //1 : in experiment
    int exp_threshold;      //experiment success threshold (die value)
    int flag_graduate;      //1 : graduated
} smm_player_t;

static smm_player_t* players = NULL;     //dynamically allocated (player_nr players)


//function prototypes
int isGraduated(void);                                  //check if any player is graduated
int generatePlayers(int n, int initEnergy);             //generate new players (dynamic allocation)
void printGrades(int player);                           //print all the grade history of the player
void goForward(int player, int step);                   //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void);                           //print all player status at the beginning of each turn
float calcAverageGrade(int player);                     //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName);         //find the grade from the player's grade history
int rolldie(int player);
void actionNode(int player);


//clear remaining characters in the input buffer
static void flushInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

//read one line of keyboard input (without '\n')
//return value : 0 - succeeded, -1 - no more input (EOF)
static int readLine(char* buf, int size)
{
    int len;

    fflush(stdout);                 //show the prompt before waiting for input
    if (fgets(buf, size, stdin) == NULL)
    {
        buf[0] = '\0';
        return -1;
    }

    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[--len] = '\0';
    else
        flushInput();               //line was too long : discard the rest

    if (len > 0 && buf[len - 1] == '\r')
        buf[--len] = '\0';

    return 0;
}

//wait until the user presses enter
static void waitKey(void)
{
    char buf[MAX_CHARNAME];
    readLine(buf, MAX_CHARNAME);
}


int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (players[i].flag_graduate == 1)
            return i + 1;   //(winner index + 1), 0 if none
    }
    return 0;
}


int generatePlayers(int n, int initEnergy)
{
    int i;

    if (n <= 0)
        return -1;

    players = (smm_player_t*)calloc(n, sizeof(smm_player_t));   //zero-initialized
    if (players == NULL)
        return -1;

    for (i = 0; i < n; i++)
    {
        printf("Input player %i name :", i);
        fflush(stdout);
        if (scanf("%199s", players[i].name) != 1)
            sprintf(players[i].name, "player%i", i);    //no input : default name
        flushInput();

        players[i].credit = 0;
        players[i].energy = initEnergy;
        players[i].position = 0;
        players[i].flag_experiment = 0;
        players[i].exp_threshold = 0;
        players[i].flag_graduate = 0;
    }
    return 0;
}


void printPlayerStatus(void)
{
    int i;

    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, players[i].position);

        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               players[i].name,
               players[i].position,
               smmObj_getObjectName(nodePtr),
               players[i].flag_experiment ? " (in experiment)" : "",
               players[i].credit,
               players[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n\n\n");
}


float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);

        sum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * credit;
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n---------------- Grade history of %s ----------------\n", players[player].name);
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  => %s, credit: %i, grade: %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  total %i lecture(s), %i credit(s), average grade: %.2f\n",
           len, players[player].credit, calcAverageGrade(player));
    printf("-----------------------------------------------------\n");
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % MAX_GRADE);
    void* gradePtr = smmObj_genObject(lectureName, smmObjType_grade, SMMNODE_TYPE_LECTURE, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    return grade;
}


void goForward(int player, int step)
{
    int i;
    void* homePtr = smmdb_getData(LISTNO_NODE, 0);

    for (i = 0; i < step; i++)
    {
        players[player].position = (players[player].position + 1) % board_nr;
        printf("  => Jump to %s\n", smmObj_getObjectName(smmdb_getData(LISTNO_NODE, players[player].position)));

        //passing (or arriving at) home : energy supply & graduation check
        if (players[player].position == 0)
        {
            players[player].energy += smmObj_getObjectEnergy(homePtr);
            printf("   -> %s passes home and charges %i (remained energy : %i)\n",
                   players[player].name, smmObj_getObjectEnergy(homePtr), players[player].energy);

            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].flag_graduate = 1;
                printf("   -> %s has %i credits and arrived at home!\n",
                       players[player].name, players[player].credit);
                return;     //game ends immediately
            }
        }
    }
}


int rolldie(int player)
{
    int c;

    printf("This is %s's turn :::: Press any key to roll a die (press g to see grade): ", players[player].name);
    fflush(stdout);
    c = getchar();
    if (c == EOF)
    {
        //input stream closed : the game cannot continue
        printf("\n[ERROR] no more input. exit the game.\n");
        free(players);
        exit(0);
    }
    if (c != '\n')
        flushInput();

    if (c == 'g')
        printGrades(player);

    return (rand() % MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, players[player].position);
    int type = smmObj_getObjectType(nodePtr);
    char* name = smmObj_getObjectName(nodePtr);
    int credit = smmObj_getObjectCredit(nodePtr);
    int energy = smmObj_getObjectEnergy(nodePtr);

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            char answer[MAX_CHARNAME];

            if (findGrade(player, name) != NULL)
            {
                printf("   -> %s already took the lecture %s!\n", players[player].name, name);
                break;
            }
            if (players[player].energy < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained energy : %i, required : %i)\n",
                       players[player].name, name, players[player].energy, energy);
                break;
            }

            while (1)
            {
                printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? :",
                       name, credit, energy);
                if (readLine(answer, MAX_CHARNAME) < 0)
                {
                    strcpy(answer, "drop");     //no more input : drop
                    printf("\n");
                }

                if (strcmp(answer, "join") == 0 || strcmp(answer, "drop") == 0)
                    break;
                printf("   -> invalid input! input \"drop\" or \"join\"!\n");
            }

            if (strcmp(answer, "join") == 0)
            {
                smmGrade_e grade = takeLecture(player, name, credit);
                players[player].credit += credit;
                players[player].energy -= energy;
                printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                       players[player].name, name, smmObj_getGradeName(grade),
                       calcAverageGrade(player), players[player].energy);
            }
            else
            {
                printf("   -> Player %s drops the lecture %s!\n", players[player].name, name);
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            players[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, players[player].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            //just staying at the laboratory does not start an experiment
            printf("   -> This is just a laboratory. %s is not in experiment.\n", players[player].name);
            break;

        case SMMNODE_TYPE_HOME:
            //energy is already supplied while passing home (goForward)
            printf("   -> %s is at home.\n", players[player].name);
            break;

        case SMMNODE_TYPE_GOTOLAB:
        {
            int i;
            int labPos = -1;

            for (i = 0; i < board_nr; i++)
            {
                if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
                {
                    labPos = i;
                    break;
                }
            }
            if (labPos < 0)
            {
                printf("   -> There is no laboratory on the board.\n");
                break;
            }

            players[player].flag_experiment = 1;
            players[player].exp_threshold = rand() % MAX_DIE + 1;
            players[player].position = labPos;
            printf("   -> OMG! This is experiment time!! %s goes to the lab %s. (success threshold : %i)\n",
                   players[player].name, smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labPos)),
                   players[player].exp_threshold);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;

            if (food_nr <= 0)
            {
                printf("   -> There is no food card.\n");
                break;
            }
            printf("   -> %s gets a food chance! press any key to pick a food card:", players[player].name);
            waitKey();

            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            players[player].energy += smmObj_getObjectEnergy(foodPtr);
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   players[player].name, smmObj_getObjectName(foodPtr),
                   smmObj_getObjectEnergy(foodPtr), players[player].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;

            if (festival_nr <= 0)
            {
                printf("   -> There is no festival card.\n");
                break;
            }
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card:", players[player].name);
            waitKey();

            festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getObjectName(festPtr));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int winner;

    (void)argc;     //not used
    (void)argv;     //not used

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        //store the parameter set
        void* nodePtr = smmObj_genObject(name, smmObjType_board, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, nodePtr);
        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               smmdb_len(LISTNO_NODE) - 1, name, smmObj_getTypeName(type), credit, energy);
    }
    fclose(fp);
    board_nr = smmdb_len(LISTNO_NODE);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0 || smmObj_getObjectType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of the board should be home!\n");
        return -1;
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        void* foodPtr = smmObj_genObject(name, smmObjType_food, 0, 0, energy, 0);
        smmdb_addTail(LISTNO_FOODCARD, foodPtr);
        printf(" => %i. %s, charge:%i\n", smmdb_len(LISTNO_FOODCARD) - 1, name, energy);
    }
    fclose(fp);
    food_nr = smmdb_len(LISTNO_FOODCARD);
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string
    {
        //store the parameter set
        void* festPtr = smmObj_genObject(name, smmObjType_festival, 0, 0, 0, 0);
        smmdb_addTail(LISTNO_FESTCARD, festPtr);
        printf(" => %i. %s\n", smmdb_len(LISTNO_FESTCARD) - 1, name);
    }
    fclose(fp);
    festival_nr = smmdb_len(LISTNO_FESTCARD);
    printf("Total number of festival cards : %i\n", festival_nr);


    //game opening
    printf("\n\n\n\n");
    printf("=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n");
    printf("\n\n\n\n");


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        int ret;

        printf("Input No. of players (1 ~ %i) :", MAX_PLAYER);
        fflush(stdout);
        ret = scanf("%i", &player_nr);
        if (ret == EOF)
        {
            printf("\n[ERROR] no input!\n");
            return -1;
        }
        if (ret != 1)
            player_nr = 0;
        flushInput();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //initial energy = home node's energy
    if (generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0))) < 0)
    {
        printf("[ERROR] failed to allocate memory for players!\n");
        return -1;
    }


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling
        die_result = rolldie(turn);
        printf("--> result : %i\n", die_result);

        if (players[turn].flag_experiment == 1)
        {
            //4-3. experiment (player in experiment cannot move)
            void* labPtr = smmdb_getData(LISTNO_NODE, players[turn].position);

            players[turn].energy -= smmObj_getObjectEnergy(labPtr);
            printf("   -> Experiment trial! (success threshold : %i, energy -%i, remained energy : %i)\n",
                   players[turn].exp_threshold, smmObj_getObjectEnergy(labPtr), players[turn].energy);

            if (die_result >= players[turn].exp_threshold)
            {
                players[turn].flag_experiment = 0;
                printf("   -> Experiment succeeded! %s can move from the next turn.\n", players[turn].name);
            }
            else
            {
                printf("   -> Experiment failed... %s needs more experiment.\n", players[turn].name);
            }
        }
        else
        {
            //4-4. go forward
            goForward(turn, die_result);

            //4-5. take action at the destination node of the board
            if (players[turn].flag_graduate == 0)
                actionNode(turn);
        }

        //4-6. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end ---------------------------------------------------------------------------------------------
    winner = isGraduated() - 1;
    printf("\n\n========================== GAME OVER ==========================\n");
    printf("Congratulations! %s graduated with %i credits!!\n", players[winner].name, players[winner].credit);
    printGrades(winner);

    free(players);
    players = NULL;

    return 0;
}
