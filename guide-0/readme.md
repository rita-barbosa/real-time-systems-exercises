# Guide 0 - Raspberry Pi Introduction

## Development on Raspberry Pi

### Exercise 1

#### TO-DO

* Develop two programs, one in Python and one in C, that turn one of the Raspberry Pi's built-in LEDs on and off. The Raspberry Pi has two built-in LEDs that can be used as needed by the programmer.

* **Developed Program:**

```python
import time

LED_PATH = "/sys/class/leds/ACT/"

def write_led_file(filename, value):
    with open(LED_PATH + filename, 'w') as f:
        f.write(value)

def led_on():
    write_led_file("brightness", "1")

def led_off():
    write_led_file("brightness", "0")

for _ in range(5):
    led_on()
    time.sleep(0.5)
    led_off()
    time.sleep(0.5)
```

### Exercise 2

#### TO-DO

* Develop another two programs, one in Python and one in C, that turn an external LED on and off via a GPIO pin on the Raspberry Pi. The test circuit is provided by the instructor.

* **Developed Program:**

```c
#include <stdio.h>
#include <unistd.h>

int main(void) {
    const char led_path = "/sys/class/leds/ACT/brightness";
    FILEled;

    for (int i = 0; i < 3; i++) {
        led = fopen(led_path, "w");
        if (led == NULL) {
            perror("Error opening LED file");
            return 1;
        }
        fprintf(led, "1");
        fcl#include <stdio.h>
#include <unistd.h>

int main(void) {
    const char led_path = "/sys/class/leds/ACT/brightness";
    FILEled;

    for (int i = 0; i < 3; i++) {
        // Turn LED ON
        led = fopen(led_path, "w");
        if (led == NULL) {
            perror("Error opening LED file");
            return 1;
        }
        fprintf(led, "1");
        fclose(led);

        sleep(1);

        // Turn LED OFF
        led = fopen(led_path, "w");
        if (led == NULL) {
            perror("Error opening LED file");
            return 1;
        }
        fprintf(led, "0");
        fclose(led);

        sleep(1);
    }

    return 0;
}
```
