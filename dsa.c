#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

// =======================================================
//                  STRUCT DEFINITIONS
// =======================================================

typedef struct RouteNode {
    char stop[50];
    struct RouteNode* next;
} RouteNode;

typedef struct Ride {
    char carType[50];
    int seats;                  // TOTAL seat count (exists and required)
    int segmentSeats[10];       // Per-segment seat availability
    RouteNode* routeHead;
    struct Ride* prev;
    struct Ride* next;
} Ride;



Ride* rideHead = NULL;

long suvEarn = 0, swiftEarn = 0, sedanEarn = 0, autoEarn = 0;

typedef struct Request {
    char name[50];
    char gender;
    int age;
    char pickup[50];
    char drop[50];
    time_t arrivalTime;
    int basePriority;
    long priority;
} Request;

typedef struct QNode {
    Request req;
    struct QNode* next;
} QNode;

QNode* front = NULL;
QNode* rear = NULL;

typedef struct StackNode {
    Request req;
    struct StackNode* next;
} StackNode;

StackNode* topStack = NULL;

Request heap[100];
int heapSize = 0;


// =======================================================
//                FUNCTION PROTOTYPES
// =======================================================
void enqueue(Request r);
void push(Request r);
Request pop();
int isStackEmpty();
void rewriteRequestFile();


// =======================================================
//                FILE HANDLING
// =======================================================

void saveRidesToFile(){
    FILE* f = fopen("rides.txt", "w");
    if(!f) return;
    Ride* t = rideHead;

    while(t){
        fprintf(f, "%s %d ", t->carType, t->seats);
        RouteNode* r = t->routeHead;
        while(r){
            fprintf(f, "%s ", r->stop);
            r = r->next;
        }
        fprintf(f, "\n");
        t = t->next;
    }
    fclose(f);
}

void saveEarningsToFile(){
    FILE* f = fopen("earnings.txt", "w");
    if(!f) return;
    fprintf(f, "SUV %ld\nSwift %ld\nSedan %ld\nAuto %ld\n",
            suvEarn, swiftEarn, sedanEarn, autoEarn);
    fclose(f);
}

void loadEarningsFromFile(){
    FILE* f = fopen("earnings.txt", "r");
    if(!f) return;
    fscanf(f, "SUV %ld\nSwift %ld\nSedan %ld\nAuto %ld\n",
           &suvEarn, &swiftEarn, &sedanEarn, &autoEarn);
    fclose(f);
}

void loadRidesFromFile(){
    FILE* f = fopen("rides.txt", "r");
    if(!f) return;

    while(!feof(f)){
        Ride *r = (Ride*)malloc(sizeof(Ride));
        RouteNode *last = NULL;

        if(fscanf(f,"%s %d", r->carType, &r->seats) != 2){
            free(r);
            break;
        }

        r->routeHead=NULL;
        for(int i=0;i<5;i++){
            RouteNode* node = (RouteNode*)malloc(sizeof(RouteNode));
            if(fscanf(f,"%s", node->stop) != 1){
                free(node);
                break;
            }
            node->next=NULL;

            if(!r->routeHead) r->routeHead=last=node;
            else last=last->next=node;
        }

        // 🔹 Initialize segmentSeats based on number of stops
        int stops = 0;
        RouteNode* c = r->routeHead;
        while(c){
            stops++;
            c = c->next;
        }
        int segCount = (stops > 1) ? stops - 1 : 0;

        for(int i = 0; i < segCount; i++)
            r->segmentSeats[i] = r->seats;

        for(int i = segCount; i < 10; i++)
            r->segmentSeats[i] = 0;

        r->prev=NULL;
        r->next=rideHead;
        if(rideHead) rideHead->prev=r;
        rideHead=r;
    }
    fclose(f);
}

void rewriteRequestFile(){
    FILE *fp = fopen("requests.txt", "w");
    if(!fp) return;

    for(int i=1;i<=heapSize;i++){
        fprintf(fp,"%s %c %d %s %s\n",
                heap[i].name, heap[i].gender, heap[i].age,
                heap[i].pickup, heap[i].drop);
    }

    QNode* q = front;
    while(q){
        fprintf(fp,"%s %c %d %s %s\n",
                q->req.name, q->req.gender, q->req.age,
                q->req.pickup, q->req.drop);
        q = q->next;
    }

    fclose(fp);
}


// =======================================================
//                HELPER FUNCTIONS
// =======================================================
void toLowerStr(char *s){
    for(int i=0;s[i];i++) s[i]=tolower(s[i]);
}

void swapReq(Request *a, Request *b){
    Request t=*a;*a=*b;*b=t;
}

void heapifyDown(int i){
    while(1){
        int l=2*i,r=2*i+1,b=i;
        if(l<=heapSize && heap[l].priority > heap[b].priority) b=l;
        if(r<=heapSize && heap[r].priority > heap[b].priority) b=r;
        if(b!=i){ swapReq(&heap[i],&heap[b]); i=b; }
        else break;
    }
}

void updateHeapPriorities(){
    time_t now=time(NULL);
    for(int i=1;i<=heapSize;i++)
        heap[i].priority = heap[i].basePriority + (now - heap[i].arrivalTime);
    for(int i=heapSize/2;i>=1;i--) heapifyDown(i);
}

void heapInsert(Request r){
    heap[++heapSize]=r;
    int i=heapSize;
    while(i>1 && heap[i].priority > heap[i/2].priority){
        swapReq(&heap[i],&heap[i/2]);
        i/=2;
    }
}

Request heapPop(){
    Request t = heap[1];
    heap[1] = heap[heapSize--];
    if(heapSize > 0) heapifyDown(1);
    return t;
}


// =======================================================
//                     QUEUE / STACK
// =======================================================

void enqueue(Request r){
    QNode *n = (QNode*)malloc(sizeof(QNode));
    n->req=r; n->next=NULL;

    if(!rear) front=rear=n;
    else rear->next=n, rear=n;
}

void push(Request r){
    StackNode* n = (StackNode*)malloc(sizeof(StackNode));
    n->req=r;
    n->next=topStack;
    topStack=n;
}

Request pop(){
    StackNode* t = topStack;
    Request r = t->req;
    topStack=t->next;
    free(t);
    return r;
}

int isStackEmpty(){ return topStack==NULL; }


// =======================================================
//                        ADD RIDE
// =======================================================
void addRide(){
    Ride* r = (Ride*)malloc(sizeof(Ride));
    RouteNode* last=NULL;

    int choice;
    printf("\nSelect Car Type:\n1. SUV(7)\n2. Swift(4)\n3. Sedan(5)\n4. Auto(3)\nChoice: ");
    scanf("%d",&choice);

    switch(choice){
        case 1: strcpy(r->carType,"SUV"); r->seats=7; break;
        case 2: strcpy(r->carType,"Swift"); r->seats=4; break;
        case 3: strcpy(r->carType,"Sedan"); r->seats=5; break;
        case 4: strcpy(r->carType,"Auto"); r->seats=3; break;
        default: printf("Invalid choice!\n"); free(r); return;
    }

    printf("Enter 5 route stops:\n");
    r->routeHead=NULL;

    for(int i=0;i<5;i++){
        RouteNode* node = (RouteNode*)malloc(sizeof(RouteNode));
        printf("Stop %d: ", i+1);
        scanf("%s", node->stop);
        toLowerStr(node->stop);
        node->next=NULL;

        if(!r->routeHead)
            r->routeHead = last = node;
        else
            last = last->next = node;
    }

// Initialize per-segment seat allocation
// (For 5 stops, we have 4 segments)
for(int i = 0; i < 4; i++){
    r->segmentSeats[i] = r->seats;   // same seats for each segment initially
}
// Optional: clear the rest, just to be safe
for(int i = 4; i < 10; i++){
    r->segmentSeats[i] = 0;
}


    // Insert at head of doubly linked list
    r->prev = NULL;
    r->next = rideHead;
    if(rideHead) rideHead->prev = r;
    rideHead = r;

    saveRidesToFile();
    printf("\nRide Added Successfully!\n");
}



// =======================================================
//                   DISPLAY RIDES
// =======================================================
void displayRides(){
    Ride* t = rideHead;
    if(!t){
        printf("No rides available!\n");
        return;
    }

    printf("\n===== AVAILABLE RIDES =====\n");
    while(t){
        printf("Car: %s \n", t->carType);
        printf("Route      : ");

        RouteNode* r = t->routeHead;
        int stops = 0;

        // Count stops
        RouteNode* temp = t->routeHead;
        while(temp){
            stops++;
            temp = temp->next;
        }

        int segCount = stops - 1;  // segments

        // Print Route
        r = t->routeHead;
        while(r){
            printf("%s", r->stop);
            if(r->next) printf(" -> ");
            r = r->next;
        }

        printf("\navl seats  : ");

        // Print seat availability only for segments, NOT last stop
        for(int i = 0; i < segCount; i++){
            if(i == 0)
                printf("%d", t->segmentSeats[0]);
            else
                printf(" -> %d", t->segmentSeats[i]);
        }

        printf("\n--------------------------\n");
        t = t->next;
    }
}
// =======================================================
//                       MATCH RIDE
// =======================================================
int matchRide(Request r, int *pi, int *di, char* usedCar){
    Ride* t = rideHead;

    while(t){
        RouteNode* c=t->routeHead;
        int pos=0;
        *pi=*di=-1;

        while(c){
            if(strcmp(c->stop,r.pickup)==0) *pi=pos;
            if(strcmp(c->stop,r.drop)==0) *di=pos;
            pos++;
            c=c->next;
        }

        if(*pi!=-1 && *di>*pi){
            int ok = 1;
            for(int i=*pi; i<*di; i++){
                if(t->segmentSeats[i] <= 0){
                    ok = 0;
                    break;
                }
            }

            if(ok){
                for(int i=*pi; i<*di; i++)
                    t->segmentSeats[i]--;

                strcpy(usedCar,t->carType);
                saveRidesToFile();
                return 1;
            }
        }
        t = t->next;
    }
    return 0;
}



// =======================================================
//                     ADD REQUEST
// =======================================================
void addRequest(){
    Request r;
    printf("\nEnter Name: "); scanf("%s", r.name);
    printf("Gender (M/F): "); scanf(" %c",&r.gender);
    printf("Age: "); scanf("%d",&r.age);
    printf("Pickup: "); scanf("%s",r.pickup);
    printf("Drop: "); scanf("%s",r.drop);

    toLowerStr(r.pickup);
    toLowerStr(r.drop);

    r.arrivalTime=time(NULL);
    r.basePriority = (r.age>=60)?3:(tolower(r.gender)=='f'?2:1);
    r.priority=r.basePriority;

    heapInsert(r);

    rewriteRequestFile();

    printf("\nRequest Added Successfully!\n");
}


// =======================================================
//                     ALLOCATE RIDE
// =======================================================
void allocateRide(){
    if(heapSize==0){
        printf("No priority requests pending!\n");
        return;
    }

    updateHeapPriorities();
    Request r = heapPop();

    int pi,di;
    char usedCar[50];

    if(!matchRide(r,&pi,&di,usedCar)){
        enqueue(r);
        rewriteRequestFile();
        printf("No matching ride found. Request moved to waiting queue.\n");
        return;
    }

    int stops = di-pi;
    int minDist = stops * 15;
    int dDist,pDist;
    int finalDist;

    printf("\nProcessing request for %s...\n", r.name);
    printf("Enter Driver Distance: "); scanf("%d",&dDist);
    printf("Enter Rider Distance: "); scanf("%d",&pDist);

    int diff = abs(dDist-pDist);
    if(dDist>=minDist && pDist>=minDist && diff<=10)
        finalDist=(dDist+pDist)/2;
    else
        finalDist=minDist;

    int cost = finalDist * 10;

    if(strcmp(usedCar,"SUV")==0) suvEarn+=cost;
    else if(strcmp(usedCar,"Swift")==0) swiftEarn+=cost;
    else if(strcmp(usedCar,"Sedan")==0) sedanEarn+=cost;
    else autoEarn+=cost;

    saveEarningsToFile();

    rewriteRequestFile();

    printf("\n===== RIDE CONFIRMED =====\n");
    printf("Passenger  : %s\n", r.name);
    printf("Car Used   : %s\n", usedCar);
    printf("From       : %s\n", r.pickup);
    printf("To         : %s\n", r.drop);
    printf("Distance   : %d km\n", finalDist);
    printf("Fare       : Rs. %d\n", cost);
    printf("=====================================\n");
}


// =======================================================
//                     CANCEL REQUEST
// =======================================================
void cancelSpecificRequest(){
    if(!front){
        printf("No waiting requests to cancel.\n");
        return;
    }

    char uname[50];
    printf("Enter username to cancel request: ");
    scanf("%s", uname);

    QNode* t=front;
    QNode* p=NULL;

    while(t && strcmp(t->req.name,uname)){
        p=t;
        t=t->next;
    }

    if(!t){
        printf("Request not found in waiting queue!\n");
        return;
    }

    if(p) p->next=t->next;
    else front=t->next;

    if(t==rear) rear=p;

    push(t->req);
    free(t);

    rewriteRequestFile();

    printf("Request %s canceled & moved to Undo stack.\n", uname);
}


// =======================================================
//                     UNDO CANCEL
// =======================================================
void undoCancel(){
    if(isStackEmpty()){
        printf("Nothing to undo!\n");
        return;
    }

    Request r = pop();
    heapInsert(r);

    rewriteRequestFile();

    printf("Undo successful. Request for %s restored.\n", r.name);
}


// =======================================================
//                     VIEW REQUESTS
// =======================================================
void viewRequests(){
    printf("\n==== PRIORITY QUEUE (HEAP) ====\n");
    for(int i=1;i<=heapSize;i++)
        printf("%s | %s -> %s | Priority: %ld\n",
               heap[i].name, heap[i].pickup, heap[i].drop, heap[i].priority);

    printf("\n==== WAITING QUEUE ====\n");
    QNode* q=front;
    while(q){
        printf("%s | %s -> %s\n",
               q->req.name, q->req.pickup, q->req.drop);
        q=q->next;
    }

    printf("\n==== UNDO STACK ====\n");
    StackNode* s=topStack;
    while(s){
        printf("%s | %s -> %s\n",
               s->req.name, s->req.pickup, s->req.drop);
        s=s->next;
    }

    printf("\n==== TOTAL EARNINGS ====\n");
    printf("SUV    : Rs %ld\n",suvEarn);
    printf("Swift  : Rs %ld\n",swiftEarn);
    printf("Sedan  : Rs %ld\n",sedanEarn);
    printf("Auto   : Rs %ld\n",autoEarn);
    printf("==============================\n");
}


// =======================================================
//                         MAIN
// =======================================================
int main(){
    loadRidesFromFile();
    loadEarningsFromFile();

    int choice;

    while(1){
        printf("\n========= CARPOOL SYSTEM MENU =========\n");
        printf("1. Add Ride\n");
        printf("2. View Rides\n");
        printf("3. Add Request\n");
        printf("4. Allocate Ride\n");
        printf("5. Cancel Request (by username from waiting queue)\n");
        printf("6. Undo Cancel\n");
        printf("7. View All Requests and total amount\n");
        printf("8. Exit\n");
        printf("Enter choice: ");
        scanf("%d",&choice);

        switch(choice){
            case 1: addRide(); break;
            case 2: displayRides(); break;
            case 3: addRequest(); break;
            case 4: allocateRide(); break;
            case 5: cancelSpecificRequest(); break;
            case 6: undoCancel(); break;
            case 7: viewRequests(); break;
            case 8: exit(0);
            default: printf("Invalid choice!\n");
        }
    }
    return 0;
}
