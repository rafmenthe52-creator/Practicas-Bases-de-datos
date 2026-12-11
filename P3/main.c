#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "utils.h"

#define MAX_NAME 256
#define MAX_TITLE 1024
#define MAX_COMMAND 32

int main(void)
{
  char command[MAX_COMMAND];
  char tableName[MAX_NAME];
  char indexName[MAX_NAME];
  char newTable[MAX_NAME];
  char bookId[MAX_NAME];
  char title[MAX_TITLE];

  Book book;
  bool tableSelected = false;
  bool running = true;
  bool validKey;
  size_t len;

  while (running)
  {
    printf("\n===== DATABASE MENU =====\n");
    printf("use    - Select a table\n");
    printf("insert - Insert a book\n");
    printf("print  - Print the index tree\n");
    printf("exit   - Exit the program\n");
    printf("\nEnter command: ");

    if (fgets(command, sizeof(command), stdin) == NULL)
      break;

    command[strcspn(command, "\n")] = '\0';

    if (strcmp(command, "use") == 0)
    {
      printf("Enter table name: ");

      if (fgets(newTable, sizeof(newTable), stdin) == NULL)
        break;

      newTable[strcspn(newTable, "\n")] = '\0';
      len = strlen(newTable);

      if (len == 0)
      {
        printf("Error: Invalid table name.\n");
        continue;
      }

      /* Add .dat extension if necessary */
      if (len < 4 || strcmp(newTable + len - 4, ".dat") != 0)
      {
        if (len + 4 >= MAX_NAME)
        {
          printf("Error: Table name too long.\n");
          continue;
        }

        strcat(newTable, ".dat");
      }

      if (createTable(newTable))
      {
        strcpy(tableName, newTable);
        replaceExtensionByIdx(tableName, indexName);

        tableSelected = true;

        printf("Table selected: %s\n", tableName);
      }
      else
      {
        printf("Error: Could not open or create table.\n");
      }
    }

    else if (strcmp(command, "insert") == 0)
    {
      if (!tableSelected)
      {
        printf("Error: No table selected.\n");
        continue;
      }

      printf("Enter book ID: ");

      if (fgets(bookId, sizeof(bookId), stdin) == NULL)
        break;

      bookId[strcspn(bookId, "\n")] = '\0';

      if (strlen(bookId) != PK_SIZE)
      {
        printf("Error: Book ID must contain %d characters.\n",
               PK_SIZE);
        continue;
      }

      /* Check that the ID is alphanumeric */
      validKey = true;

      for (size_t i = 0; i < PK_SIZE; i++)
      {
        if (!isalnum((unsigned char) bookId[i]))
          validKey = false;
      }

      if (!validKey)
      {
        printf("Error: Invalid book ID.\n");
        continue;
      }

      printf("Enter book title: ");

      if (fgets(title, sizeof(title), stdin) == NULL)
        break;

      title[strcspn(title, "\n")] = '\0';

      /* Initialize the book */
      memcpy(book.book_id, bookId, PK_SIZE);
      book.title_len = strlen(title);
      book.title = title;

      if (addTableEntry(&book, tableName, indexName))
        printf("Book inserted successfully.\n");
      else
        printf("Error: Could not insert book.\n");
    }

    else if (strcmp(command, "print") == 0)
    {
      if (!tableSelected)
      {
        printf("Error: No table selected.\n");
        continue;
      }

      printf("\n===== INDEX TREE =====\n");

      printTree((size_t) -1, indexName);
    }

    else if (strcmp(command, "exit") == 0)
    {
      running = false;
    }

    else
    {
      printf("Error: Unknown command.\n");
    }
  }

  printf("Exiting program...\n");

  return EXIT_SUCCESS;
}