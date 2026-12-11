#define STB_IMAGE_IMPLEMENTATION
#include "scenes.h"

int main() {
    std::clog << "Choose a scene:\n"
              << "1. Snowman\n"
              << "2. Bouncing spheres\n"
              << "3. Cube map\n"
              << "4. Cornell scene\n"
              << "Scene number: " << std::flush;

    int choice;
    if (!(std::cin >> choice)) {
        std::cerr << "Enter a scene number from 1 to 4.\n";
        return 1;
    }

    switch (choice) {
        case 1: snowman_scene(); break;
        case 2: bouncing_spheres(); break;
        case 3: cube_map_scene(); break;
        case 4: cornell_scene(); break;
        default:
            std::cerr << "Enter a scene number from 1 to 4.\n";
            return 1;
    }
}
