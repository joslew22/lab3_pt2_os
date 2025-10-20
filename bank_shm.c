#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

// Structure to hold shared data between processes
struct SharedData {
    int BankAccount;  // Shared bank account balance
    int Turn;         // 0 = Parent's turn, 1 = Child's turn
};

// Function prototypes
void ParentProcess(struct SharedData *shm);
void ChildProcess(struct SharedData *shm);

int main(int argc, char *argv[])
{
    int ShmID;
    struct SharedData *ShmPTR;
    pid_t pid;
    int status;
    
    // Seed random number generator with current time
    srand(time(NULL));
    
    // Create shared memory segment for BankAccount and Turn
    ShmID = shmget(IPC_PRIVATE, sizeof(struct SharedData), IPC_CREAT | 0666);
    if (ShmID < 0) {
        printf("*** shmget error ***\n");
        exit(1);
    }
    printf("Shared memory segment created...\n");
    
    // Attach shared memory to address space
    ShmPTR = (struct SharedData *) shmat(ShmID, NULL, 0);
    if ((int) ShmPTR == -1) {
        printf("*** shmat error ***\n");
        exit(1);
    }
    printf("Shared memory attached...\n");
    
    // Initialize shared variables
    ShmPTR->BankAccount = 0;
    ShmPTR->Turn = 0;  // Start with parent's turn
    
    printf("Initial BankAccount = $%d, Turn = %d\n\n", 
           ShmPTR->BankAccount, ShmPTR->Turn);
    
    // Fork child process
    pid = fork();
    
    if (pid < 0) {
        printf("*** fork error ***\n");
        exit(1);
    }
    else if (pid == 0) {
        // ========== CHILD PROCESS (Poor Student) ==========
        // Re-seed random in child to ensure different sequence
        srand(time(NULL) + getpid());
        ChildProcess(ShmPTR);
        exit(0);
    }
    else {
        // ========== PARENT PROCESS (Dear Old Dad) ==========
        ParentProcess(ShmPTR);
        
        // Wait for child to complete
        wait(&status);
        printf("\nChild process has completed\n");
        
        // Print final balance
        printf("Final BankAccount Balance: $%d\n", ShmPTR->BankAccount);
        
        // Cleanup shared memory
        shmdt((void *) ShmPTR);
        shmctl(ShmID, IPC_RMID, NULL);
        printf("Shared memory cleaned up\n");
    }
    
    return 0;
}

// Parent Process - Dear Old Dad
void ParentProcess(struct SharedData *shm)
{
    int i, account, balance;
    
    printf("Dear Old Dad process started (PID: %d)\n\n", getpid());
    
    for (i = 0; i < 25; i++) {
        // Step 1: Sleep random 0-5 seconds
        sleep(rand() % 6);
        
        // Step 2: Copy BankAccount to local variable
        account = shm->BankAccount;
        
        // Step 3: Wait for Turn = 0 (Parent's turn)
        while (shm->Turn != 0)
            ; // Busy wait - do nothing until it's parent's turn
        
        // Step 4: Check if account needs money (<=100)
        if (account <= 100) {
            // Generate random deposit amount between 0-100
            balance = rand() % 101;
            
            // Check if random number is even or odd
            if (balance % 2 == 0) {
                // Even number - make deposit
                account += balance;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n", 
                       balance, account);
            } 
            else {
                // Odd number - no money to give
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        } 
        else {
            // Account has more than $100
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", 
                   account);
        }
        
        // Copy local variable back to shared memory
        shm->BankAccount = account;
        
        // Step 5: Set Turn = 1 (Child's turn)
        shm->Turn = 1;
    }
    
    printf("\nDear Old Dad finished 25 iterations\n");
}

// Child Process - Poor Student
void ChildProcess(struct SharedData *shm)
{
    int i, account, balance;
    
    printf("Poor Student process started (PID: %d)\n\n", getpid());
    
    for (i = 0; i < 25; i++) {
        // Step 1: Sleep random 0-5 seconds
        sleep(rand() % 6);
        
        // Step 2: Copy BankAccount to local variable
        account = shm->BankAccount;
        
        // Step 3: Wait for Turn = 1 (Child's turn)
        while (shm->Turn != 1)
            ; // Busy wait - do nothing until it's child's turn
        
        // Step 4: Generate random withdrawal amount between 0-50
        balance = rand() % 51;
        printf("Poor Student needs $%d\n", balance);
        
        // Step 5 & 6: Check if withdrawal is possible
        if (balance <= account) {
            // Sufficient funds - make withdrawal
            account -= balance;
            printf("Poor Student: Withdraws $%d / Balance = $%d\n", 
                   balance, account);
        } 
        else {
            // Insufficient funds
            printf("Poor Student: Not Enough Cash ($%d)\n", account);
        }
        
        // Step 7: Copy local variable back to shared memory
        shm->BankAccount = account;
        
        // Step 8: Set Turn = 0 (Parent's turn)
        shm->Turn = 0;
    }
    
    printf("\nPoor Student finished 25 iterations\n");
}