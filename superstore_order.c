#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_RECORDS 10000
#define REGION_TABLE_SIZE 5

typedef struct{
    int rowID;
    char orderID[20];
    char orderDate[20];
    char shipDate[20];
    char shipMode[20];
    char customerID[20];
    char customerName[50];
    char segment[30];
    char country[50];
    char city[50];
    char state[50];
    char postalCode[20];
    char region[20];
    char productID[50];
    char category[30];
    char sub_category[30];
    char productName[100];

    double sales;
    int quantity;
    double discount;
    double profit;
}rawRecords;

rawRecords database[MAX_RECORDS];
int current_db_size = 0;

typedef struct managerNode {
    char region[20];
    char managerName[50];
    struct managerNode *next;
} managerNode;

managerNode *managerTable[REGION_TABLE_SIZE];

//Product has the same order ID
typedef struct itemNode{
    int arrayIndex;
    struct itemNode *next;
}itemNode;

//AVL Tree setup
typedef struct AVLNode{
    unsigned long hashKey;
    char orderID[20];
    int returned;
    itemNode *head;
    int height;

    struct AVLNode *left;
    struct AVLNode *right;
}AVLNode;

AVLNode *root = NULL;

//Polyminal rolling hash function
unsigned long hashing(const char *orderID){
    const int p = 53;
    int mod = 1e9 + 9;
    unsigned long hash_value = 0;
    unsigned long p_pow = 1;

    int c;
    while((c = *orderID++)){
        hash_value = (hash_value + c * p_pow) % mod;
        p_pow = (p * p_pow) % mod;
    }
    
    return hash_value;
}

unsigned long getOrderHashKey(const char *orderID){
    return hashing(orderID);
}

int getRegionHashIndex(const char *region){
    return hashing(region) % REGION_TABLE_SIZE;
}

//Insert AVL
int height (AVLNode *node){
    if(node == NULL) return 0;
    return node->height;
}

int max(int a, int b){
    return (a > b) ? a : b;
}

int getBalance(AVLNode *node){
    if(node == NULL) return 0;
    return height(node->left) - height(node->right);
}

AVLNode *createNewNode (unsigned long hashKey, const char *orderID, int arrayIndex){
    AVLNode *node = (AVLNode *)malloc(sizeof(AVLNode));

    node->hashKey = hashKey;
    strcpy(node->orderID, orderID);
    node->returned = 0;

    itemNode *newItem = (itemNode *)malloc(sizeof(itemNode));
    newItem->arrayIndex = arrayIndex;
    newItem->next = NULL;

    node->head = newItem;
    node->left = NULL;
    node->right = NULL;
    node->height = 1;

    return node;
}

AVLNode *rotateRight(AVLNode *x){
    AVLNode *y = x->left;
    AVLNode *y_child = y->right;

    y->right = x;
    x->left = y_child;

    x->height = 1 + max(height(x->left), height(x->right));
    y->height = 1 + max(height(y->left), height(y->right));

    return y;
}

AVLNode *rotateLeft(AVLNode *x){
    AVLNode *y = x->right;
    AVLNode *y_child = y->left;

    y->left = x;
    x->right = y_child;

    x->height = 1 + max(height(x->left), height(x->right));
    y->height = 1 + max(height(y->left), height(y->right));

    return y;
}

AVLNode *insert(AVLNode *node, unsigned long hashKey, const char *orderID, int arrayIndex){
    if(node == NULL)
        return createNewNode(hashKey, orderID, arrayIndex);
    
    if(hashKey < node->hashKey)
        node->left = insert(node->left, hashKey, orderID, arrayIndex);
    else if(hashKey > node->hashKey)
        node->right = insert(node->right, hashKey, orderID, arrayIndex);
    else{
        int cmp = strcmp(orderID, node->orderID);

        if(cmp < 0)
            node->left = insert(node->left, hashKey, orderID, arrayIndex);
        else if(cmp > 0)
            node->right = insert(node->right, hashKey, orderID, arrayIndex);
        else {
            itemNode *newItemNode = (itemNode *)malloc(sizeof(itemNode));
            newItemNode->arrayIndex = arrayIndex;
            
            newItemNode->next = node->head;
            node->head = newItemNode;

            return node;
        }
    }
    node->height = 1 + max(height(node->left), height(node->right));
    
    int balance = getBalance(node);
    
    if(balance > 1 && getBalance(node->left) >= 0)
        return rotateRight(node);

    if(balance < -1 && getBalance(node->right) <= 0)
        return rotateLeft(node);

    if(balance > 1 && getBalance(node->left) < 0){
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    if(balance < -1 && getBalance(node->right) > 0){
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

//Input data from file
char *parseToken (char **cursor){
    if(cursor == NULL || *cursor == NULL || **cursor == '\0')
        return NULL;
    
    char *token_start = *cursor;
    char *p = *cursor;
    int in_array = 0;

    if(*p == '"'){
        in_array = 1;
        token_start++;
        p++;
    }

    while(*p != '\0'){
        if(*p == '"'){
            in_array = !in_array;
        }
        else if(*p == ',' && !in_array){
            *p = '\0';
            *cursor = p + 1;

            int len = strlen(token_start);
            if(len > 0 && token_start[len - 1] == '"'){
                token_start[len - 1] = '\0';
            }
            return token_start;
        }
        p++;
    }

    *cursor = p;
    int len = strlen(token_start);
    if(len > 0 && token_start[len - 1] == '"'){
        token_start[len - 1] = '\0';
    }
    return token_start;

}

void loadOrdersFromFile(const char *filepath){
    FILE *file = fopen(filepath, "r");
    if(file == NULL) {
        printf("No orders file found.\n");
        return;
    };

    char buffer[1024];

    if(fgets(buffer, sizeof(buffer), file) == NULL){
        fclose(file);
        return;
    }
    
    while(fgets(buffer, sizeof(buffer), file)){
        buffer[strcspn(buffer, "\n")] = '\0';

        char *cursor = buffer;

        char *token = parseToken(&cursor);
        if(token == NULL) continue;

        database[current_db_size].rowID = atoi(token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].orderID, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].orderDate, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].shipDate, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].shipMode, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].customerID, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].customerName, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].segment, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].country, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].city, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].state, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].postalCode, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].region, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].productID, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].category, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].sub_category, token);

        token = parseToken(&cursor);
        if(token != NULL) strcpy(database[current_db_size].productName, token);

        token = parseToken(&cursor);
        if(token != NULL) database[current_db_size].sales = atof(token);

        token = parseToken(&cursor);
        if(token != NULL) database[current_db_size].quantity = atoi(token);

        token = parseToken(&cursor);
        if(token != NULL) database[current_db_size].discount = atof(token);

        token = parseToken(&cursor);
        if(token != NULL) database[current_db_size].profit = atof(token);

        unsigned long hashKey = getOrderHashKey(database[current_db_size].orderID);

        root = insert(root, hashKey, database[current_db_size].orderID, current_db_size);

        current_db_size++;
    }
    fclose(file);
}

AVLNode* search(AVLNode *node, unsigned long hashKey, const char *orderID){
    if(node == NULL) return NULL;

    if(hashKey < node->hashKey)
        return search(node->left, hashKey, orderID);
    else if(hashKey > node->hashKey)
        return search(node->right, hashKey, orderID);
    else {
        int cmp = strcmp(node->orderID, orderID);

        if(cmp < 0)
            return search(node->left, hashKey, orderID);
        else if(cmp > 0)
            return search(node->right, hashKey, orderID);
        else 
            return node;
    }
}

void loadReturnsFromFile (const char *filepath){
    FILE *file = fopen(filepath, "r");

    if(file == NULL) {
        printf("No returns file found.\n");
        return;
    }

    char buffer[100];

    if(fgets(buffer, sizeof(buffer), file) == NULL){
        fclose(file);
        return;
    }

    while(fgets(buffer, sizeof(buffer), file) != NULL){
        buffer[strcspn(buffer, "\n")] = '\0';

        char *cursor = buffer;
        char *returnedStatus = parseToken(&cursor);
        char *orderID = parseToken(&cursor);

        if(!returnedStatus && !orderID){
            if(strcmp(returnedStatus, "Yes") == 0){
                unsigned long hashKey = getOrderHashKey(orderID);
                AVLNode *target = search(root, hashKey, orderID);

                target->returned = 1;
            }
        }
    }
    fclose(file);
}

void insertManager(const char *person, const char *region){
    int index = getRegionHashIndex(region);

    managerNode *newNode = (managerNode *)malloc(sizeof(managerNode));
    strcpy(newNode->managerName, person);
    strcpy(newNode->region, region);

    newNode->next = managerTable[index];
    managerTable[index] = newNode;
}

void loadPeopleFromFile (const char *filepath){
    for(int i = 0; i < REGION_TABLE_SIZE; i++)
        managerTable[i] = NULL;
    
    FILE *file = fopen(filepath, "r");
    
    if(file == NULL) {
        printf("No people file found.\n");
        return;
    }
    
    char buffer[256];

    if(fgets(buffer, sizeof(buffer), file) == NULL){
        fclose(file);
        return;
    }

    while(fgets(buffer, sizeof(buffer), file) != NULL){
        buffer[strcspn(buffer, "\n")] = '\0';

        char *cursor = buffer;
        char *person = parseToken(&cursor);
        char *region = parseToken(&cursor);

        if(person != NULL && region != NULL)
            insertManager(person, region);
    }
    fclose(file);
}

char *getManagerName(const char *region){
    int index = getRegionHashIndex(region);
    managerNode *current = managerTable[index];

    while(current != NULL){
        if(strcmp(current->region, region) == 0)
            return current->managerName;
        current = current->next;
    }
    return "Unknown";
}

//Find item using orderID
void searchOrder(const char *orderID){
    printf("Searching order %s...\n", orderID);

    unsigned long hashKey = getOrderHashKey(orderID);
    AVLNode *target = search(root, hashKey, orderID);
    
    if(target == NULL) {
        printf("No order found\n");
        return;
    }

    if(target->returned == 1)
        printf("Order is returned\n");
    else 
        printf("Transaction Complete\n");

    printf("--------------------------------------\n");
    printf("%-50s | %-10s | %-10s | %-10s | %-10s | %-20s \n", "Product Name", "Sales", "Quantity", "Discount", "Profit", "Manager");

    itemNode *currentItem = target->head;
    int itemCount = 0;
    double totalSales = 0;
    double totalProfit = 0;

    while(currentItem != NULL){
        int index = currentItem->arrayIndex;
        char *productName = database[index].productName;
        int quantity = database[index].quantity;
        double sales = database[index].sales;
        double discount = database[index].discount;
        double profit = database[index].profit;
        char *region = database[index].region;
        char *managerName = getManagerName(region);

        printf("%-50s | %-10.4lf | %-10d | %-10.4lf | %-10.4lf | %-20s \n", productName, sales, quantity, discount, profit, managerName);

        totalSales += sales;
        totalProfit += profit;
        itemCount++;

        currentItem = currentItem->next;
    }
    printf("--------------------------------------\n");
    printf("Total Items: %d\n", itemCount);
    printf("Total Sales: %.4lf\n", totalSales);
    printf("Total Profit: %.4lf\n", totalProfit);
    printf("======================================\n");
}

void clearInputBuffer(){
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void readInputString(char *buffer, int size){
    if(fgets(buffer, size, stdin) != NULL){
        size_t len = strlen(buffer);
        if(len > 0 && buffer[len - 1] == '\n')
            buffer[len - 1] = '\0';
    }
}

void addNewOrderItem(){
    if(current_db_size > MAX_RECORDS){
        printf("Exceed Max Records.\n");
        return;
    }

    char orderID[20];
    char orderDate[20];
    char shipDate[20];
    char shipMode[20];
    char customerID[20];
    char customerName[50];
    char segment[30];
    char country[50];
    char city[50];
    char state[50];
    char postalCode[20];
    char region[20];
    char productID[50];
    char category[30];
    char sub_category[30];
    char productName[100];
    double sales;
    int quantity;
    double discount;
    double profit;

    printf("Order ID: ");
    scanf("%s", orderID);

    printf("Order Date: ");
    scanf("%s", orderDate);

    printf("Ship Date: ");
    scanf("%s", shipDate);
    clearInputBuffer();

    printf("Ship Mode: ");
    readInputString(shipMode, sizeof(shipMode));

    printf("Customer ID: ");
    scanf("%s", customerID);
    clearInputBuffer();

    printf("Customer Name: ");
    readInputString(customerName, sizeof(customerName));

    printf("Segment: ");
    readInputString(segment, sizeof(segment));

    printf("Country: ");
    readInputString(country, sizeof(country));

    printf("City: ");
    readInputString(city, sizeof(city));

    printf("State: ");
    readInputString(state, sizeof(state));

    printf("Postal Code: ");
    scanf("%s", postalCode);

    printf("Region: ");
    scanf("%s", region);

    printf("Product ID: ");
    scanf("%s", productID);

    clearInputBuffer();

    printf("Category: ");
    readInputString(category, sizeof(category));

    printf("Sub-Category: ");
    scanf("%s", sub_category);
    clearInputBuffer();

    printf("Product Name: ");
    readInputString(productName, sizeof(productName));

    printf("Sales: ");
    scanf("%lf", &sales);

    printf("Quantity: ");
    scanf("%d", &quantity);

    printf("Discount: ");
    scanf("%lf", &discount);

    printf("Profit: ");
    scanf("%lf", &profit);

    clearInputBuffer();

    database[current_db_size].rowID = current_db_size;
    strcpy(database[current_db_size].orderID, orderID);
    strcpy(database[current_db_size].orderDate, orderDate);
    strcpy(database[current_db_size].shipDate, shipDate);
    strcpy(database[current_db_size].shipMode, shipMode);
    strcpy(database[current_db_size].customerID, customerID);
    strcpy(database[current_db_size].customerName, customerName);
    strcpy(database[current_db_size].segment, segment);
    strcpy(database[current_db_size].country, country);
    strcpy(database[current_db_size].city, city);
    strcpy(database[current_db_size].state, state);
    strcpy(database[current_db_size].postalCode, postalCode);
    strcpy(database[current_db_size].region, region);
    strcpy(database[current_db_size].productID, productID);
    strcpy(database[current_db_size].category, category);
    strcpy(database[current_db_size].sub_category, sub_category);
    strcpy(database[current_db_size].productName, productName);
    database[current_db_size].sales = sales;
    database[current_db_size].quantity = quantity;
    database[current_db_size].discount = discount;
    database[current_db_size].profit = profit;

    unsigned long hashKey = getOrderHashKey(orderID);
    root = insert(root, hashKey, orderID, current_db_size);

    current_db_size++;

    printf("Updated!");
}

AVLNode *minValue(AVLNode *node){
    AVLNode *current = node;
    while(current->left != NULL){
        current = current->left;
    }
    return current;
}

AVLNode *deleteNode(AVLNode *node, unsigned long hashKey, const char *orderID){
    if(node == NULL) return node;

    if(hashKey < node->hashKey)
        return deleteNode(node->left, hashKey, orderID);
    else if(hashKey > node->hashKey)
        return deleteNode(node->right, hashKey, orderID);
    else{
        int cmp = strcmp(node->orderID, orderID);

        if(cmp < 0) node->left = deleteNode(node->left, hashKey, orderID);
        else if(cmp > 0) node->right = deleteNode(node->right, hashKey, orderID);
        else{
            itemNode *current = node->head;
            while(current != NULL){
                itemNode *temp = current;
                current = current->next;
                free(temp);
            }
        }

        if(node->left == NULL || node->right == NULL){
            AVLNode *temp = NULL;
            if(node->left == NULL) temp = node->right;
            else temp = node->left;
            
            if(temp == NULL){
                temp = node;
                node = NULL;
            }
            else
                *node = *temp;
            free(temp);
        }
        else {
            AVLNode *temp = minValue(node->right);
            node->hashKey = temp->hashKey;
            strcpy(node->orderID, temp->orderID);
            node->returned = temp->returned;
            node->head = temp->head;

            temp->head = NULL;
            node->right = deleteNode(node->right, temp->hashKey, temp->orderID);
        }
    }

    if(node == NULL) return node;
    node->height = 1 + max(height(node->right), height(node->left));

    int balance = getBalance(node);

    if(balance > 1 && getBalance(node->left) >= 0)
        return rotateRight(node);

    if(balance < -1 && getBalance(node->right) <= 0)
        return rotateLeft(node);

    if(balance > 1 && getBalance(node->left) < 0){
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    if(balance < -1 && getBalance(node->right) > 0){
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

void deleteItem(char *orderID, int arrayIndex){
    unsigned long hashKey = getOrderHashKey(orderID);
    AVLNode *target_node = search(root, hashKey, orderID);

    if(target_node == NULL){
        printf("No order found.");
        return;
    }

    itemNode *current = target_node->head;
    itemNode *prev = NULL;

    while(current != NULL){
        int index = current->arrayIndex;

        if(index == arrayIndex){
            if(prev == NULL)
                target_node->head = current->next;
            else
                prev->next = current->next;

            free(current);
            printf("Delete succesfully product: %s \n", database[index].productName);

            if(target_node->head == NULL){
                printf("Empty order. Start delete order: %s\n", orderID);
                root = deleteNode(root, hashKey, orderID);
                printf("Delete succesfully order: %s\n", orderID);
            }
            return;
        }
        prev = current;
        current = current->next;
    }

    printf("No item found: %s\n", database[arrayIndex].productName);
}

//Save data to file
void exportOrder (AVLNode *node, FILE *file){
    if(node == NULL) return;

    exportOrder(node->left, file);

    itemNode *currentItem = node->head;

    while(currentItem != NULL){
        int index = currentItem->arrayIndex;
        rawRecords r = database[index];

        fprintf(file, "%d, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, \"%s\", %lf, %d, %lf, %lf",
                r.rowID, r.orderID, r.orderDate, r.shipDate, r.shipMode, r.customerID, r.customerName, r.segment, 
                r.country, r.city, r.state, r.postalCode, r.region, r.productID, r.category, r.sub_category, r.productName, 
                r.sales, r.quantity, r.discount, r.profit);
        
        currentItem = currentItem->next;
    }
    exportOrder(node->right, file);
}

void saveDataToFile(){
    const char *exportFileName = "Exported_Superstore_Orders.csv";

    FILE *file = fopen(exportFileName, "w");
    
    if(file == NULL){
        printf("Can not create file.\n");
        return;
    }

    printf("Creating file...\n");
    fprintf(file, "Row ID,Order ID,Order Date,Ship Date,Ship Mode,Customer ID,Customer Name,Segment,Country,City,State,Postal Code,Region,Product ID,Category,Sub-Category,Product Name,Sales,Quantity,Discount,Profit\n");

    exportOrder(root, file);

    fclose(file);
    printf("Data save succesfully. %s\n", exportFileName);
}


int main (){
    printf("Setting up...\n");

    loadOrdersFromFile("Sample - Superstore - Orders.csv");
    loadReturnsFromFile("Sample - Superstore - Returns.csv");
    loadPeopleFromFile("Sample - Superstore - People.csv");

    printf("Set up complete.\n");

    int choice;
    char orderID[20];
    int rowID;

    do{
        printf("======================================\n");
        printf("SUPERSTORE ORDER MANAGEMENT SYSTEM\n");
        printf("1. Searching Order\n");
        printf("2. Add/Update Order\n");
        printf("3. Delete item\n");
        printf("4. Delete order\n");
        printf("5. Save data to file\n");
        printf("0. Exit program\n");
        printf("======================================\n");
        printf("Choose function (0-5): ");

        scanf("%d", &choice);
        clearInputBuffer();

        switch(choice){
            case 1:
                printf("------ ORDER SEARCHING ------\n");
                printf("Input order ID: ");
                if(fgets(orderID, sizeof(orderID), stdin)){
                    orderID[strcspn(orderID, "\r\n")] = '\0';
                    searchOrder(orderID);
                }
                break;
            
            case 2:
                printf("------- ADD/UPDATE ORDER --------\n");
                addNewOrderItem();
                break;
            
            case 3:
                printf("---- DELETE ITEM ----\n");
                printf("Input Order ID: ");

                if(fgets(orderID, sizeof(orderID), stdin)){
                    orderID[strcspn(orderID, "\r\n")] = '\0';

                    printf("Input product's row ID: ");
                    scanf("%d", &rowID);
                    clearInputBuffer();
                    deleteItem(orderID, rowID);
                }
                break;
            
            case 4: 
                printf("------ DELETE ORDER ------\n");
                printf("Input order ID: ");

                if(fgets(orderID, sizeof(orderID), stdin)){
                    orderID[strcspn(orderID, "\r\n")] = '\0';

                    unsigned long hashKey = getOrderHashKey(orderID);
                    root = deleteNode(root, hashKey, orderID);

                    printf("Delete successfully order: %s\n", orderID);
                }
                break;
            
            case 5:
                printf("----- SAVE DATA TO FILE -----\n");
                printf("Saving...\n");
                saveDataToFile();
                break;
            
            case 0:
                printf("======================================\n");
                break;
            
            default: 
                printf("Invalid choice. Please choose from 1 to 5.");
                break;
        }
    }while(choice != 0);

    return 0;
}
