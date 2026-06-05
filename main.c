#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define WIDTH 60
#define HEIGHT 20
#define MAX_OBJECTS 100

// Character array to store the canvas
char canvas[HEIGHT][WIDTH];

// Enum for shape types
typedef enum {
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;

// Coordinate data structures
typedef struct {
    int x1, y1;
    int x2, y2;
} LineData;

typedef struct {
    int x1, y1;
    int x2, y2;
} RectData;

typedef struct {
    int cx, cy;
    int r;
} CircleData;

typedef struct {
    int x1, y1;
    int x2, y2;
    int x3, y3;
} TriangleData;

// Unified graphic object structure
typedef struct {
    int id;
    ShapeType type;
    union {
        LineData line;
        RectData rect;
        CircleData circle;
        TriangleData triangle;
    } data;
} GraphicObject;

// Global array of objects and counter
GraphicObject objects[MAX_OBJECTS];
int object_count = 0;
int next_id = 1;

// Function declarations
void clear_canvas();
void plot(int x, int y);
void draw_line(int x1, int y1, int x2, int y2);
void draw_rectangle(int x1, int y1, int x2, int y2);
void draw_circle(int cx, int cy, int r);
void draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3);
void redraw_all();
void display_canvas();
void list_objects();
int delete_object(int id);
void clear_input_buffer();
int get_int_input(const char* prompt);
int get_x_input(const char* prompt);
int get_y_input(const char* prompt);

// --- Drawing Implementation ---

// Initialize the 2D array with background character '_'
void clear_canvas() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            canvas[y][x] = '_';
        }
    }
}

// Safely plot a point to the canvas with boundary checks
void plot(int x, int y) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
        canvas[y][x] = '*';
    }
}

// Bresenham's Line Algorithm
void draw_line(int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        plot(x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

// Draw a rectangle by drawing 4 outline lines
void draw_rectangle(int x1, int y1, int x2, int y2) {
    int min_x = (x1 < x2) ? x1 : x2;
    int max_x = (x1 > x2) ? x1 : x2;
    int min_y = (y1 < y2) ? y1 : y2;
    int max_y = (y1 > y2) ? y1 : y2;

    // Draw horizontal borders
    for (int x = min_x; x <= max_x; x++) {
        plot(x, min_y);
        plot(x, max_y);
    }
    // Draw vertical borders
    for (int y = min_y; y <= max_y; y++) {
        plot(min_x, y);
        plot(max_x, y);
    }
}

// Helper to plot 8-way symmetric points for a circle
void plot_circle_points(int cx, int cy, int x, int y) {
    plot(cx + x, cy + y);
    plot(cx - x, cy + y);
    plot(cx + x, cy - y);
    plot(cx - x, cy - y);
    plot(cx + y, cy + x);
    plot(cx - y, cy + x);
    plot(cx + y, cy - x);
    plot(cx - y, cy - x);
}

// Bresenham's/Midpoint Circle Drawing Algorithm
void draw_circle(int cx, int cy, int r) {
    if (r < 0) return;
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

    plot_circle_points(cx, cy, x, y);
    while (y >= x) {
        x++;
        if (d > 0) {
            y--;
            d = d + 4 * (x - y) + 10;
        } else {
            d = d + 4 * x + 6;
        }
        plot_circle_points(cx, cy, x, y);
    }
}

// Draw a triangle by connecting three vertices with lines
void draw_triangle(int x1, int y1, int x2, int y2, int x3, int y3) {
    draw_line(x1, y1, x2, y2);
    draw_line(x2, y2, x3, y3);
    draw_line(x3, y3, x1, y1);
}

// Clear the canvas and redraw all active objects
void redraw_all() {
    clear_canvas();
    for (int i = 0; i < object_count; i++) {
        GraphicObject obj = objects[i];
        switch (obj.type) {
            case SHAPE_LINE:
                draw_line(obj.data.line.x1, obj.data.line.y1, obj.data.line.x2, obj.data.line.y2);
                break;
            case SHAPE_RECTANGLE:
                draw_rectangle(obj.data.rect.x1, obj.data.rect.y1, obj.data.rect.x2, obj.data.rect.y2);
                break;
            case SHAPE_CIRCLE:
                draw_circle(obj.data.circle.cx, obj.data.circle.cy, obj.data.circle.r);
                break;
            case SHAPE_TRIANGLE:
                draw_triangle(obj.data.triangle.x1, obj.data.triangle.y1,
                              obj.data.triangle.x2, obj.data.triangle.y2,
                              obj.data.triangle.x3, obj.data.triangle.y3);
                break;
        }
    }
}

// Print the canvas grid with row and column headers/indices
void display_canvas() {
    printf("\n");
    // Column Header (Tens Digit)
    printf("    ");
    for (int x = 0; x < WIDTH; x++) {
        if (x % 10 == 0) {
            printf("%d", x / 10);
        } else {
            printf(" ");
        }
    }
    printf("\n");

    // Column Header (Units Digit)
    printf("    ");
    for (int x = 0; x < WIDTH; x++) {
        printf("%d", x % 10);
    }
    printf("\n");

    // Border line
    printf("   +");
    for (int x = 0; x < WIDTH; x++) {
        printf("-");
    }
    printf("+\n");

    // Print rows
    for (int y = 0; y < HEIGHT; y++) {
        printf("%2d |", y);
        for (int x = 0; x < WIDTH; x++) {
            printf("%c", canvas[y][x]);
        }
        printf("|\n");
    }

    // Border line
    printf("   +");
    for (int x = 0; x < WIDTH; x++) {
        printf("-");
    }
    printf("+\n\n");
}

// --- Object Management Implementation ---

// List all active graphic objects
void list_objects() {
    if (object_count == 0) {
        printf("No active objects in the picture.\n");
        return;
    }
    printf("\n--- Active Objects List ---\n");
    for (int i = 0; i < object_count; i++) {
        GraphicObject obj = objects[i];
        printf("ID: %3d | ", obj.id);
        switch (obj.type) {
            case SHAPE_LINE:
                printf("Line      | Start: (%d, %d), End: (%d, %d)\n",
                       obj.data.line.x1, obj.data.line.y1,
                       obj.data.line.x2, obj.data.line.y2);
                break;
            case SHAPE_RECTANGLE:
                printf("Rectangle | Top-Left: (%d, %d), Bottom-Right: (%d, %d)\n",
                       obj.data.rect.x1, obj.data.rect.y1,
                       obj.data.rect.x2, obj.data.rect.y2);
                break;
            case SHAPE_CIRCLE:
                printf("Circle    | Center: (%d, %d), Radius: %d\n",
                       obj.data.circle.cx, obj.data.circle.cy,
                       obj.data.circle.r);
                break;
            case SHAPE_TRIANGLE:
                printf("Triangle  | V1: (%d, %d), V2: (%d, %d), V3: (%d, %d)\n",
                       obj.data.triangle.x1, obj.data.triangle.y1,
                       obj.data.triangle.x2, obj.data.triangle.y2,
                       obj.data.triangle.x3, obj.data.triangle.y3);
                break;
        }
    }
    printf("---------------------------\n");
}

// Delete an object by ID and shift remaining objects
int delete_object(int id) {
    int index = -1;
    for (int i = 0; i < object_count; i++) {
        if (objects[i].id == id) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        return 0; // Failure (ID not found)
    }

    // Shift left to fill the gap
    for (int i = index; i < object_count - 1; i++) {
        objects[i] = objects[i + 1];
    }
    object_count--;
    
    // Refresh the canvas
    redraw_all();
    return 1; // Success
}

// --- Robust Input Handlers ---

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int get_int_input(const char* prompt) {
    int val;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &val) == 1) {
            clear_input_buffer();
            return val;
        } else {
            printf("Invalid input! Please enter a valid integer.\n");
            clear_input_buffer();
        }
    }
}

int get_x_input(const char* prompt) {
    while (1) {
        int val = get_int_input(prompt);
        if (val >= 0 && val < WIDTH) {
            return val;
        }
        printf("Out of bounds! X coordinate must be between 0 and %d.\n", WIDTH - 1);
    }
}

int get_y_input(const char* prompt) {
    while (1) {
        int val = get_int_input(prompt);
        if (val >= 0 && val < HEIGHT) {
            return val;
        }
        printf("Out of bounds! Y coordinate must be between 0 and %d.\n", HEIGHT - 1);
    }
}

// --- Main Menu Interface ---

int main() {
    clear_canvas();
    printf("==========================================\n");
    printf("      WELCOME TO THE 2D GRAPHICS EDITOR   \n");
    printf("==========================================\n");

    while (1) {
        printf("\n=== Main Menu ===\n");
        printf("1. Display Canvas\n");
        printf("2. Add Object\n");
        printf("3. Delete Object\n");
        printf("4. List Active Objects\n");
        printf("5. Clear All Objects\n");
        printf("6. Exit\n");

        int choice = get_int_input("Enter choice (1-6): ");

        switch (choice) {
            case 1:
                display_canvas();
                break;
            case 2: {
                if (object_count >= MAX_OBJECTS) {
                    printf("Error: Maximum object limit reached (%d objects)!\n", MAX_OBJECTS);
                    break;
                }
                printf("\n--- Add Object ---\n");
                printf("1. Line\n");
                printf("2. Rectangle\n");
                printf("3. Circle\n");
                printf("4. Triangle\n");
                printf("5. Back to Main Menu\n");
                int subchoice = get_int_input("Enter shape choice (1-5): ");
                
                if (subchoice == 5) break;

                GraphicObject new_obj;
                new_obj.id = next_id++;
                int valid = 1;

                if (subchoice == 1) {
                    new_obj.type = SHAPE_LINE;
                    printf("Adding a line:\n");
                    new_obj.data.line.x1 = get_x_input("  Start X: ");
                    new_obj.data.line.y1 = get_y_input("  Start Y: ");
                    new_obj.data.line.x2 = get_x_input("  End X: ");
                    new_obj.data.line.y2 = get_y_input("  End Y: ");
                } else if (subchoice == 2) {
                    new_obj.type = SHAPE_RECTANGLE;
                    printf("Adding a rectangle:\n");
                    new_obj.data.rect.x1 = get_x_input("  Corner 1 X: ");
                    new_obj.data.rect.y1 = get_y_input("  Corner 1 Y: ");
                    new_obj.data.rect.x2 = get_x_input("  Opposite Corner 2 X: ");
                    new_obj.data.rect.y2 = get_y_input("  Opposite Corner 2 Y: ");
                } else if (subchoice == 3) {
                    new_obj.type = SHAPE_CIRCLE;
                    printf("Adding a circle:\n");
                    new_obj.data.circle.cx = get_x_input("  Center X: ");
                    new_obj.data.circle.cy = get_y_input("  Center Y: ");
                    while (1) {
                        int r = get_int_input("  Radius: ");
                        if (r >= 0) {
                            new_obj.data.circle.r = r;
                            break;
                        }
                        printf("Radius must be non-negative!\n");
                    }
                } else if (subchoice == 4) {
                    new_obj.type = SHAPE_TRIANGLE;
                    printf("Adding a triangle:\n");
                    new_obj.data.triangle.x1 = get_x_input("  Vertex 1 X: ");
                    new_obj.data.triangle.y1 = get_y_input("  Vertex 1 Y: ");
                    new_obj.data.triangle.x2 = get_x_input("  Vertex 2 X: ");
                    new_obj.data.triangle.y2 = get_y_input("  Vertex 2 Y: ");
                    new_obj.data.triangle.x3 = get_x_input("  Vertex 3 X: ");
                    new_obj.data.triangle.y3 = get_y_input("  Vertex 3 Y: ");
                } else {
                    printf("Invalid shape selection!\n");
                    valid = 0;
                }

                if (valid) {
                    objects[object_count++] = new_obj;
                    redraw_all();
                    printf("Object added successfully with ID %d!\n", new_obj.id);
                    display_canvas();
                }
                break;
            }
            case 3: {
                if (object_count == 0) {
                    printf("No objects to delete.\n");
                    break;
                }
                list_objects();
                int id = get_int_input("Enter the ID of the object to delete: ");
                if (delete_object(id)) {
                    printf("Object with ID %d deleted successfully.\n", id);
                    display_canvas();
                } else {
                    printf("Error: Object with ID %d not found.\n", id);
                }
                break;
            }
            case 4:
                list_objects();
                break;
            case 5:
                object_count = 0;
                redraw_all();
                printf("All objects cleared.\n");
                display_canvas();
                break;
            case 6:
                printf("Thank you for using the 2D Graphics Editor. Goodbye!\n");
                return 0;
            default:
                printf("Invalid selection! Please enter a choice between 1 and 6.\n");
                break;
        }
    }
}
