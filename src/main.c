
#include "app/app.h"

sk_app_t app;

int main(int argc, char *argv[]) {
    if (sk_app_run(&app) != 0) {
        return -1; 
    }
	return 0;
}
