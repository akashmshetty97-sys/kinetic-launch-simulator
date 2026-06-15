/*
 * =======================================================
 * =======================================================
 * * KINETIC LAUNCH SYSTEM SIMULATOR
 * * Inspired by SpinLaunch - Angular Momentum Based
 * Launch
 * *
 * * Physics Concept:
 * * - A satellite is attached to a rotating arm
 * * - As arm length decreases, velocity increases
 * * - Law: Angular Momentum L = m * v * r = constant
 * * - When velocity >= orbital velocity, satellite is release
 * d
 * * =======================================================
 * =======================================================
 */

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

// ---- CONSTANTS ----
#define PI 3.14159265358979
#define ORBITAL_VELOCITY 7900.0 // m/s - minimum speed to reach Low Earth Orbit
#define ESCAPE_VELOCITY 11200.0 // m/s - speed to escape Earth completely
#define GRAVITY 9.81           // m/s^2
#define TRADITIONAL_COST 10000000.0 // $10 million average traditional rocket launch cost

// ---- STRUCT to store satellite and rotor data ----
// Think of struct as a box that holds related data together
typedef struct {
    double mass;             // kg - mass of satellite
    double arm_length;       // meters - current length of rotating arm
    double initial_arm;      // meters - starting arm length
    double rpm;              // rotations per minute
    double velocity;         // m/s - current tangential velocity
    double angular_momentum; // conserved quantity
} RotorSystem;

// ---- STRUCT to store launch results ----
typedef struct {
    double release_velocity;   // m/s
    double release_arm_length; // meters
    double max_altitude;       // meters
    double flight_time;        // seconds
    double range;              // meters (horizontal distance)
    double cost_savings;       // USD
    int reached_orbit;         // 1 = yes, 0 = no
} LaunchResult;

// =======================================================
// =======================================================
// // FUNCTION: Calculate tangential velocity from RPM and radius
// // Formula: v = (2 * PI * r * rpm) / 60
// // =======================================================
// =======================================================
double calculate_velocity(double arm_length, double rpm) {
    return (2.0 * PI * arm_length * rpm) / 60.0;
}

// =======================================================
// =======================================================
// // FUNCTION: Simulate arm shortening using angular momentum conservation
// // L = m * v * r = constant
// // So: v_new = L / (m * r_new)
// // =======================================================
// =======================================================
void simulate_arm_shortening(RotorSystem *rotor, LaunchResult *result) {
    double step = 0.1; // reduce arm by 0.1 meters each step
    double min_arm = 1.0; // minimum arm length in meters

    printf("\n--- SIMULATION STARTING ---\n");
    printf("%-15s %-20s %-20s\n", "Arm Length(m)", "Velocity(m/s)", "Status");
    printf("-------------------------------------------------------------\n");

    // Loop: keep shortening arm until velocity >= orbital velocity or arm too short
    while (rotor->arm_length > min_arm) {
        
        // Calculate new velocity using angular momentum conservation
        // L = m * v * r => v = L / (m * r)
        rotor->velocity = rotor->angular_momentum / (rotor->mass * rotor->arm_length);

        // Print current state every 5 meters for readability
        if ((int)(rotor->arm_length * 10) % 50 == 0) {
            printf("%-15.2f %-20.2f", rotor->arm_length, rotor->velocity);

            if (rotor->velocity < ORBITAL_VELOCITY)
                printf(" Spinning up...\n");
            else if (rotor->velocity < ESCAPE_VELOCITY)
                printf(" ** ORBITAL VELOCITY REACHED! **\n");
            else
                printf(" ** ESCAPE VELOCITY REACHED! **\n");
        }

        // Check if we reached orbital velocity - RELEASE POINT!
        if (rotor->velocity >= ORBITAL_VELOCITY && result->release_velocity == 0) {
            result->release_velocity = rotor->velocity;
            result->release_arm_length = rotor->arm_length;
            result->reached_orbit = 1;
            printf("\n>>> SATELLITE RELEASEED at arm length: %.2f m\n", rotor->arm_length);
            printf(">>> Release Velocity: %.2f m/s\n", rotor->velocity);
            break;
        }

        // Reduce arm length by step
        rotor->arm_length -= step;
    }

    // If velocity never reached orbital velocity
    if (result->release_velocity == 0) {
        result->release_velocity = rotor->velocity;
        result->release_arm_length = rotor->arm_length;
        result->reached_orbit = 0;
    }
}

// =======================================================
// =======================================================
// // FUNCTION: Calculate trajectory after release
// // Using projectile motion equations:
// // Max height: h = v^2 / (2 * g)
// // Flight time: t = 2 * v / g (for vertical component)
// // Range: R = v^2 * sin(2 * angle) / g
// // =======================================================
// =======================================================
void calculate_trajectory(LaunchResult *result, double launch_angle_deg) {
    double angle_rad = launch_angle_deg * PI / 180.0; // convert degrees to radians
    double v = result->release_velocity;

    double v_vertical = v * sin(angle_rad); // vertical component
    double v_horizontal = v * cos(angle_rad); // horizontal component

    // Max altitude reached
    result->max_altitude = (v_vertical * v_vertical) / (2.0 * GRAVITY);

    // Total flight time (time to go up and come back)
    result->flight_time = (2.0 * v_vertical) / GRAVITY;

    // Horizontal range
    result->range = v_horizontal * result->flight_time;
}

// =======================================================
// =======================================================
// // FUNCTION: Calculate cost savings vs traditional rocket
// // =======================================================
// =======================================================
void calculate_cost(LaunchResult *result, double system_cost) {
    result->cost_savings = TRADITIONAL_COST - system_cost;
}

// =======================================================
// =======================================================
// // FUNCTION: Save results to CSV file
// // =======================================================
// =======================================================
void save_to_csv(RotorSystem *rotor, LaunchResult *result, double launch_angle) {
    FILE *file = fopen("launch_results.csv", "w");

    if (file == NULL) {
        printf("Error: Could not create CSV file!\n");
        return;
    }

    // Write headers
    fprintf(file, "Parameter,Value,Unit\n");
    fprintf(file, "Satellite Mass,%.2f,kg\n", rotor->mass);
    fprintf(file, "Initial Arm Length,%.2f,meters\n", rotor->initial_arm);
    fprintf(file, "Initial RPM,%.2f,RPM\n", rotor->rpm);
    fprintf(file, "Release Arm Length,%.2f,meters\n", result->release_arm_length);
    fprintf(file, "Release Velocity,%.2f,m/s\n", result->release_velocity);
    fprintf(file, "Launch Angle,%.2f,degrees\n", launch_angle);
    fprintf(file, "Max Altitude,%.2f,meters\n", result->max_altitude);
    fprintf(file, "Max Altitude,%.2f,km\n", result->max_altitude / 1000.0);
    fprintf(file, "Flight Time,%.2f,seconds\n", result->flight_time);
    fprintf(file, "Range,%.2f,meters\n", result->range);
    fprintf(file, "Orbital Velocity Required,%.2f,m/s\n", ORBITAL_VELOCITY);
    fprintf(file, "Reached Orbit,%s,\n", result->reached_orbit ? "YES" : "NO");
    fprintf(file, "Cost Savings vs Rocket,$%.2f,USD\n", result->cost_savings);

    fclose(file);
    printf("\nResults saved to launch_results.csv\n");
}

// =======================================================
// =======================================================
// // FUNCTION: Print final summary report
// // =======================================================
// =======================================================
void print_report(RotorSystem *rotor, LaunchResult *result, double launch_angle) {
    printf("\n");
    printf("=============================================================\n");
    printf("        KINETIC LAUNCH SYSTEM - FINAL REPORT\n");
    printf("=============================================================\n");
    printf(" Satellite Mass         : %.2f kg\n", rotor->mass);
    printf(" Initial Arm Length     : %.2f m\n", rotor->initial_arm);
    printf(" Initial RPM            : %.2f RPM\n", rotor->rpm);
    printf(" Angular Momentum       : %.2f kg.m2/s\n", rotor->angular_momentum);
    printf("-------------------------------------------------------------\n");
    printf(" Release Arm Length     : %.2f m\n", result->release_arm_length);
    printf(" Release Velocity       : %.2f m/s (%.2f km/s)\n", result->release_velocity, result->release_velocity / 1000.0);
    printf(" Launch Angle           : %.2f degrees\n", launch_angle);
    printf("-------------------------------------------------------------\n");
    printf(" Max Altitude           : %.2f m (%.2f km)\n", result->max_altitude, result->max_altitude / 1000.0);
    printf(" Flight Time            : %.2f seconds\n", result->flight_time);
    printf(" Range                  : %.2f m (%.2f km)\n", result->range, result->range / 1000.0);
    printf("-------------------------------------------------------------\n");
    printf(" Orbital Velocity Needed: %.2f m/s\n", ORBITAL_VELOCITY);
    
    if (result->reached_orbit) {
        printf(" Status                 : SUCCESS - ORBIT REACHED!\n");
    } else {
        printf(" Status                 : FAILED - Need higher RPM or longer arm\n");
    }
    
    printf("-------------------------------------------------------------\n");
    printf(" Cost Savings vs Rocket : $%.2f USD\n", result->cost_savings);
    printf("=============================================================\n");
}

// =======================================================
// =======================================================
// // MAIN FUNCTION - Entry point of the program
// // =======================================================
// =======================================================
int main() {
    RotorSystem rotor;
    LaunchResult result = {0, 0, 0, 0, 0, 0, 0}; // initialize all to 0
    double launch_angle, system_cost;

    printf("=============================================================\n");
    printf("        KINETIC LAUNCH SYSTEM SIMULATOR v1.0\n");
    printf("        Inspired by SpinLaunch - Angular Momentum Launch\n");
    printf("=============================================================\n\n");

    // ---- Get user inputs ----
    printf("Enter satellite mass (kg)       : ");
    scanf("%lf", &rotor.mass);

    printf("Enter initial arm length (meters) : ");
    scanf("%lf", &rotor.arm_length);
    rotor.initial_arm = rotor.arm_length; // save initial value

    printf("Enter rotor speed (RPM)          : ");
    scanf("%lf", &rotor.rpm);

    printf("Enter launch angle (degrees, 0-90): ");
    scanf("%lf", &launch_angle);

    printf("Enter system operating cost (USD) : ");
    scanf("%lf", &system_cost);

    // ---- Calculate initial velocity ----
    double initial_velocity = calculate_velocity(rotor.arm_length, rotor.rpm);
    printf("\nInitial Tangential Velocity: %.2f m/s\n", initial_velocity);

    // ---- Calculate angular momentum (conserved throughout) ----
    // L = m * v * r
    rotor.angular_momentum = rotor.mass * initial_velocity * rotor.arm_length;
    printf("Angular Momentum (conserved): %.2f kg.m2/s\n", rotor.angular_momentum);

    // ---- Run simulation ----
    simulate_arm_shortening(&rotor, &result);

    // ---- Calculate trajectory ----
    calculate_trajectory(&result, launch_angle);

    // ---- Calculate cost savings ----
    calculate_cost(&result, system_cost);

    // ---- Print final report ----
    print_report(&rotor, &result, launch_angle);

    // ---- Save to CSV ----
    save_to_csv(&rotor, &result, launch_angle);

    printf("\nThank you for using Kinetic Launch Simulator!\n");
    printf("Concept inspired by SpinLaunch Inc.\n\n");

    return 0;
}
