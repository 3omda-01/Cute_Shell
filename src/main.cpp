#include <Arduino.h>
static const char* builtins[] = {
    "exit",
    "echo",
    "type",
    "help",
    "led"
};
#define NUM_BUILTINS 5
#define MAX_ARGS 10
#define MAX_CMD_LEN 100
#define PROMPT "$ "
int is_builtin(const char* cmd);
int tokenize(char* str, char* args[], int max_args);
void print_help(void);
void handle_led_command(int argc, char* args[]);
int tokenize(char* str, char* args[], int max_args) {
    int count = 0;
    int i = 0;
    while (str[i] == ' ') i++;
    while (str[i] != '\0' && count < max_args) {
        args[count] = &str[i];
        count++;
        while (str[i] != ' ' && str[i] != '\0') {
            i++;
        }
        if (str[i] == ' ') {
            str[i] = '\0';
            i++;
        }
        while (str[i] == ' ') i++;
    }

    return count;
}
int is_builtin(const char* cmd) {
    for (int i = 0; i < NUM_BUILTINS; i++) {
        if (strcmp(cmd, builtins[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
void print_help(void) {
    Serial.println("Available commands:");
    Serial.println("  exit    - Exit the shell");
    Serial.println("  echo    - Echo arguments");
    Serial.println("  type    - Check command type");
    Serial.println("  help    - Show this help");
    Serial.println("  led     - Control LED (on/off/blink)");
    Serial.println("Example: led on, led off, led blink 500");
}
void handle_led_command(int argc, char* args[]) {
    if (argc < 2) {
        Serial.println("Usage: led <on|off|blink> [delay_ms]");
        return;
    }
    if (strcmp(args[1], "on") == 0) {
        digitalWrite(LED_BUILTIN, HIGH);
        Serial.println("LED turned ON");
    }
    else if (strcmp(args[1], "off") == 0) {
        digitalWrite(LED_BUILTIN, LOW);
        Serial.println("LED turned OFF");
    }
    else if (strcmp(args[1], "blink") == 0) {
        int delay_ms = 500; // default
        if (argc >= 3) {
            delay_ms = atoi(args[2]);
            if (delay_ms < 10) delay_ms = 10;
            if (delay_ms > 5000) delay_ms = 5000;
        }
        Serial.print("Blinking LED every ");
        Serial.print(delay_ms);
        Serial.println(" ms (press any key to stop)");

        // Blink until any key is pressed
        unsigned long last_blink = 0;
        bool led_state = LOW;

        while (Serial.available() == 0) {
            unsigned long now = millis();
            if (now - last_blink >= delay_ms) {
                led_state = !led_state;
                digitalWrite(LED_BUILTIN, led_state);
                last_blink = now;
            }
        }

        // Clear any input
        while (Serial.available() > 0) Serial.read();
        digitalWrite(LED_BUILTIN, LOW);
        Serial.println("Blinking stopped");
    }
    else {
        Serial.println("Invalid option. Use: on, off, or blink");
    }
}

void setup() {
    Serial.begin(9600);

    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    while (!Serial) {
        delay(10);
    }

    Serial.println("Type 'help' for available commands");
    Serial.println(PROMPT);
}

void loop() {
    static char cmd[MAX_CMD_LEN];
    static int cmd_index = 0;
    while (Serial.available() > 0) {
        char c = Serial.read();
        if (c == '\b' || c == 127) {
            if (cmd_index > 0) {
                cmd_index--;
                Serial.print("\b \b");
            }
        }
        else if (c == '\r' || c == '\n') {
            Serial.println();
            if (cmd_index > 0) {
                cmd[cmd_index] = '\0';
                char* args[MAX_ARGS];
                int arg_count = tokenize(cmd, args, MAX_ARGS);
                if (arg_count > 0) {
                    if (strcmp(args[0], "exit") == 0) {
                        Serial.println("Goodbye!");
                        while (1) {}
                    }
                    else if (strcmp(args[0], "echo") == 0) {
                        if (arg_count == 1) {
                            Serial.println();
                        } else {
                            for (int i = 1; i < arg_count; i++) {
                                Serial.print(args[i]);
                                if (i < arg_count - 1) {
                                    Serial.print(" ");
                                }
                            }
                            Serial.println();
                        }
                    }
                    else if (strcmp(args[0], "type") == 0) {
                        if (arg_count < 2) {
                            Serial.println("type: missing argument");
                        } else {
                            for (int i = 1; i < arg_count; i++) {
                                if (is_builtin(args[i])) {
                                    Serial.print(args[i]);
                                    Serial.println(" is a shell builtin");
                                } else {
                                    Serial.print(args[i]);
                                    Serial.println(": not found");
                                }
                            }
                        }
                    }
                    else if (strcmp(args[0], "help") == 0) {
                        print_help();
                    }
                    else if (strcmp(args[0], "led") == 0) {
                        handle_led_command(arg_count, args);
                    }
                    else {
                        Serial.print(args[0]);
                        Serial.println(": command not found");
                    }
                }
            }
            cmd_index = 0;
            Serial.print(PROMPT);
        }
        else if (cmd_index < MAX_CMD_LEN - 1) {
            cmd[cmd_index++] = c;
            Serial.print(c);
        }
    }
}