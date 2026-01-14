#include <wiringPi.h>
#include <wiringPiSPI.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <dirent.h>
#include <time.h>
#include <sys/types.h>

#define SPI_CHAN 0
#define SPI_SPEED 500000
// gcc -o wpi_exam_led wpi_exam_led.c $(pkg-config --cflags --libs libwiringpi2)

// struct dirent {
//     ino_t d_ino; /* inode number */
//     off_t d_off; /* offset to the next dirent */
//     unsigned short d_reclen; /* length of this record */
//     unsigned char d_type; /* type of file */
//     char d_name[256]; /* filename */
// };

// Odroid
// Groud
// 5V
// MOSI, MISO, CS, CLK

static int myFd;

uint16_t get_max_temp()
{
  struct dirent *entry;
  char d_name[256];
  char content[64];
  uint16_t max_temp;

  DIR *dir = opendir("/sys/class/hwmon/");
  if (dir == NULL)
  {
    return 0;
  }

  while ((entry = readdir(dir)) != NULL)
  {

    if (strlen(entry->d_name) > 2)
    {
      sprintf(d_name, "/sys/class/hwmon/%s/name", entry->d_name);

      FILE *fp = fopen(d_name, "r");
      if (fp == NULL)
      {
        continue;
      }

      fgets(content, 64, fp);

      fclose(fp);

      if (strcmp(content, "drivetemp\n") == 0)
      {
        sprintf(d_name, "/sys/class/hwmon/%s/temp1_input", entry->d_name);

        FILE *tfp = fopen(d_name, "r");
        if (tfp == NULL)
        {
          continue;
        }

        fgets(content, 64, tfp);

        uint16_t temp = atoi(content);

        if (temp > max_temp)
        {
          max_temp = temp;
        }

        // printf("%u\n", max_temp);

        fclose(tfp);
      }
    }
  }

  closedir(dir);

  return max_temp;
}

int main(void)
{
  unsigned char buff[3];
  uint8_t failcount = 0;
  uint8_t cur_temp;
  uint16_t temp;
  time_t now;
  char time_str[64];

  printf("Starting wiringpi\n");

  wiringPiSetup();

  if ((myFd = wiringPiSPISetup(SPI_CHAN, SPI_SPEED)) < 0)
  {
    fprintf(stderr, "Can't open the SPI bus: %s\n", strerror(errno));
    exit(EXIT_FAILURE);
  }

  printf("Setup complete\n");
  fflush(stdout);

  for (;;)
  {
    temp = get_max_temp();

    // Get the current time
    now = time(NULL);
    // Convert the time to a local time string
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));

    if (temp >= 1000)
    { // success
      cur_temp = (uint8_t)(temp / 1000);
    }
    else
    {
      cur_temp = 0;
    }

    printf("[%s] Current temp: %u\n", time_str, cur_temp);

    buff[0] = cur_temp;
    buff[1] = cur_temp;
    buff[2] = cur_temp;
    // buff[0] = 0x00;
    // buff[1] = 0x00;
    // buff[2] = 0x00;
    // digitalWrite (CS_PIN, LOW);
    if (wiringPiSPIDataRW(SPI_CHAN, buff, 2) == -1)
    {
      printf("[%s] SPI failure\n", time_str);
      failcount++;

      if (failcount > 10)
        break;
    }
    else
    {
      failcount = 0;
      printf("[%s] SPI success\n", time_str);
    }

    fflush(stdout);
    delay(20000); // 20 seconds
  }

  close(myFd);

  if (failcount > 10)
  {
    exit(EXIT_FAILURE);
  }

  return 0;
}
