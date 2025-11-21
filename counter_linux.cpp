#include <iostream>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <semaphore.h>
#include <cstring>
using namespace std;

const char *SHM_NAME = "/my_counter_shm_cpp";
const char *SEM_NAME = "/my_counter_sem_cpp";

int main(int argc, char** argv)
{
	if(argc < 2) {
		cout << "Usage: " << argv[0] << " run | clean\n";
		return 1;
	}

	if(strcmp(argv[1], "clean") == 0) {
		shm_unlink(SHM_NAME);
		sem_unlink(SEM_NAME);
		cout << "Shared memory + semaphore removed.\n";
		return 0;
	}

	// cream memoria partajata
	int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
	if(fd < 0) {
		perror("shm_open");
		return 1;
	}

	if(ftruncate(fd, sizeof(int)) < 0) {
		perror("ftruncate");
		return 1;
	}

	int *counter = (int*) mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

	if(counter == MAP_FAILED) {
		perror("mmap");
		return 1;
	}

	// cream semaforul
	sem_t *sem = sem_open(SEM_NAME, O_CREAT, 0666, 1);
	if(sem == SEM_FAILED) {
		perror("sem_open");
		return 1;
	} 
	
	srand(time(NULL) ^ getpid());
	
	// initializam counter-ul daca este nevoie
	sem_wait(sem);
	if(*counter <= 0 || *counter >= 1000)
		*counter = 0;
	sem_post(sem);

	while(true) {
		sem_wait(sem);

		int val = *counter;
		if(val >= 1000) {
			sem_post(sem);
			break;
		}

		int coin = (rand() % 2) + 1;
		int increments = 0;

		while(coin == 2 && val < 1000) {
			val++;
			*counter = val;
			increments++;

			cout << "[pid " << getpid() << "] wrote " << val << " (inc=" << increments << ")\n";

			usleep(1000);
			coin = (rand() % 2) + 1;
		}

		sem_post(sem);

		if(val >= 1000) break;

		usleep(5000);
	}

	// afisam valoarea finala
	sem_wait(sem);
	int final = *counter;
	sem_post(sem);

	cout << "[pid " << getpid() << "] final counter = " << final << endl;

	munmap(counter, sizeof(int));
	close(fd);
	sem_close(sem);
	return 0;
}

