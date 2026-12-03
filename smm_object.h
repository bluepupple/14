//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
#define SMMNODE_TYPE_LECTURE       0
#define SMMNODE_TYPE_RESTAURANT    1
#define SMMNODE_TYPE_LABORATORY    2
#define SMMNODE_TYPE_HOME          3
#define SMMNODE_TYPE_GOTOLAB       4
#define SMMNODE_TYPE_FOODCHANCE    5
#define SMMNODE_TYPE_FESTIVAL      6

#define MAX_NODETYPE               7


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    smmGrade_Aplus = 0,
    smmGrade_A0,
    smmGrade_Aminus,
    smmGrade_Bplus,
    smmGrade_B0,
    smmGrade_Bminus,
    smmGrade_Cplus,
    smmGrade_C0,
    smmGrade_Cminus
} smmGrade_e;

#define MAX_GRADE                  9


/* object type : what an object represents */
typedef enum smmObjType {
    smmObjType_board = 0,   //board node
    smmObjType_food,        //food card
    smmObjType_festival,    //festival card
    smmObjType_grade        //lecture history (grade)
} smmObjType_e;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);


//member retrieving
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectObjType(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
int smmObj_getObjectGrade(void* obj);


//element to string / value
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(int grade);
float smmObj_getGradePoint(int grade);


#endif /* smm_object_h */
