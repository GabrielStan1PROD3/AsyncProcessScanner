#include <windows.h>
#include "LibraryLoader.h"
#include <stdio.h>
#include "NtStructs.h"
#include "NtRawBuffer.h"
#include "StringBuilder.h"
#include "AsyncProcessScanner.h"
int main ()
{

    AsyncProcessScanner scanner;
    if (scanner.InitScanner())
    {
        scanner.StartThreading();
    }
    printf("Values");
    return 0;
}