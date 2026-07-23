#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rfid.h"

void showMenu(void)
{
    printf("\n========== RFID Member System ==========\n");
    printf("1. Init card (write name & initial balance)\n");
    printf("2. Query member info (name + balance)\n");
    printf("3. Recharge\n");
    printf("4. Consume\n");
    printf("0. Exit\n");
    printf("=========================================\n");
    printf("Please select: ");
}

// Convert cents to yuan string (e.g., 1234 -> "12.34")
void printYuan(unsigned short fen)
{
    printf("%d.%02d yuan", fen / 100, fen % 100);
}

int main()
{
    int choice;
    unsigned char name[17];
    unsigned short balance, amount;
    int ret;
    char inputName[20];

    while (1)
    {
        showMenu();
        scanf("%d", &choice);
        getchar(); // consume newline

        switch (choice)
        {
            case 1: // Init card
                printf("Enter member name (pinyin, max 16 chars): ");
                fgets(inputName, sizeof(inputName), stdin);
                inputName[strcspn(inputName, "\n")] = '\0';
                printf("Enter initial amount (yuan, e.g., 100.00): ");
                float money;
                scanf("%f", &money);
                getchar();
                balance = (unsigned short)(money * 100 + 0.5);

                printf("Please place the card on the reader...\n");
                ret = RfidWriteName((unsigned char*)inputName);
                if (ret != 0)
                {
                    printf("Write name failed, please retry!\n");
                    break;
                }
                ret = RfidWriteBalance(balance);
                if (ret != 0)
                {
                    printf("Write balance failed, please retry!\n");
                    break;
                }
                printf("Init successful!\nName: %s\nBalance: ", inputName);
                printYuan(balance);
                printf("\n");
                break;

            case 2: // Query info
                printf("Please place the card on the reader...\n");
                if (RfidReadName(name) != 0)
                {
                    printf("Read card failed, please retry!\n");
                    break;
                }
                balance = RfidReadBalance();
                printf("\nMember name: %s\n", name);
                printf("Balance: ");
                printYuan(balance);
                printf("\n");
                break;

            case 3: // Recharge
                printf("Enter amount to recharge (yuan): ");
                scanf("%f", &money);
                getchar();
                amount = (unsigned short)(money * 100 + 0.5);
                if (amount == 0)
                {
                    printf("Invalid amount!\n");
                    break;
                }

                printf("Please place the card on the reader...\n");
                balance = RfidReadBalance();
                if (balance == 0 && money != 0) // maybe read failed, but amount !=0
                {
                    printf("Read card failed, please retry!\n");
                    break;
                }
                balance += amount;
                if (RfidWriteBalance(balance) != 0)
                {
                    printf("Recharge failed, please retry!\n");
                    break;
                }
                printf("Recharge successful!\nNew balance: ");
                printYuan(balance);
                printf("\n");
                break;

            case 4: // Consume
                printf("Enter amount to pay (yuan): ");
                scanf("%f", &money);
                getchar();
                amount = (unsigned short)(money * 100 + 0.5);
                if (amount == 0)
                {
                    printf("Invalid amount!\n");
                    break;
                }

                printf("Please place the card on the reader...\n");
                balance = RfidReadBalance();
                if (balance == 0 && money != 0)
                {
                    printf("Read card failed, please retry!\n");
                    break;
                }
                if (balance < amount)
                {
                    printf("Insufficient balance! Current balance: ");
                    printYuan(balance);
                    printf("\n");
                    break;
                }
                balance -= amount;
                if (RfidWriteBalance(balance) != 0)
                {
                    printf("Payment failed, please retry!\n");
                    break;
                }
                printf("Payment successful!\nNew balance: ");
                printYuan(balance);
                printf("\n");
                break;

            case 0:
                printf("Exit system.\n");
                return 0;

            default:
                printf("Invalid option, please try again.\n");
        }
    }
    return 0;
}