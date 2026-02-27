#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Involute Spur Gear Calculator
 *
 * Collects all inputs needed to fully define an involute spur gear pair
 * and computes the standard geometry parameters.
 */

typedef struct {
    int    num_teeth;
    double module;
    double pressure_angle_deg;
    double face_width;
    double addendum_coeff;   /* ha* — typically 1.0              */
    double dedendum_coeff;   /* hf* — typically 1.25             */
    double profile_shift;    /* x  — 0 for standard, non-zero for corrected */
} GearInput;

typedef struct {
    double pitch_diameter;
    double base_circle_diameter;
    double outside_diameter;
    double root_diameter;
    double addendum;
    double dedendum;
    double whole_depth;
    double working_depth;
    double clearance;
    double circular_pitch;
    double tooth_thickness;
    double base_pitch;
} GearResults;

/* ------------------------------------------------------------------ */
static double deg_to_rad(double deg) { return deg * M_PI / 180.0; }

/* Read a positive integer from stdin with a prompt */
static int read_int(const char *prompt) {
    int val;
    printf("%s", prompt);
    if (scanf("%d", &val) != 1 || val <= 0) {
        fprintf(stderr, "Error: expected a positive integer.\n");
        exit(EXIT_FAILURE);
    }
    return val;
}

/* Read a positive double from stdin with a prompt */
static double read_positive_double(const char *prompt) {
    double val;
    printf("%s", prompt);
    if (scanf("%lf", &val) != 1 || val <= 0.0) {
        fprintf(stderr, "Error: expected a positive number.\n");
        exit(EXIT_FAILURE);
    }
    return val;
}

/* Read a double (may be zero or negative, e.g. profile shift) */
static double read_double(const char *prompt) {
    double val;
    printf("%s", prompt);
    if (scanf("%lf", &val) != 1) {
        fprintf(stderr, "Error: expected a number.\n");
        exit(EXIT_FAILURE);
    }
    return val;
}

/* ------------------------------------------------------------------ */
static void collect_gear_input(const char *label, GearInput *g) {
    printf("\n=== %s ===\n", label);
    g->num_teeth        = read_int   ("  Number of teeth (N)                  : ");
    g->module           = read_positive_double("  Module [mm] (m)                      : ");
    g->pressure_angle_deg = read_positive_double("  Pressure angle [deg] (e.g. 20)       : ");
    g->face_width       = read_positive_double("  Face width [mm] (F)                  : ");
    g->addendum_coeff   = read_positive_double("  Addendum coefficient (ha*, typ. 1.0) : ");
    g->dedendum_coeff   = read_positive_double("  Dedendum coefficient (hf*, typ. 1.25): ");
    g->profile_shift    = read_double("  Profile shift coefficient (x, 0=std) : ");
}

/* Compute derived geometry from inputs */
static GearResults compute(const GearInput *g) {
    GearResults r;
    double phi = deg_to_rad(g->pressure_angle_deg);

    r.addendum           = (g->addendum_coeff + g->profile_shift) * g->module;
    r.dedendum           = (g->dedendum_coeff - g->profile_shift) * g->module;
    r.pitch_diameter     = g->module * g->num_teeth;
    r.base_circle_diameter = r.pitch_diameter * cos(phi);
    r.outside_diameter   = r.pitch_diameter + 2.0 * r.addendum;
    r.root_diameter      = r.pitch_diameter - 2.0 * r.dedendum;
    r.whole_depth        = r.addendum + r.dedendum;
    r.working_depth      = 2.0 * g->addendum_coeff * g->module;
    r.clearance          = r.whole_depth - r.working_depth;
    r.circular_pitch     = M_PI * g->module;
    r.tooth_thickness    = r.circular_pitch / 2.0
                           + 2.0 * g->profile_shift * g->module * tan(phi);
    r.base_pitch         = r.circular_pitch * cos(phi);

    return r;
}

static void print_results(const char *label, const GearResults *r) {
    printf("\n--- %s Results ---\n", label);
    printf("  Pitch diameter       (d)  : %10.4f mm\n", r->pitch_diameter);
    printf("  Base circle diameter (db) : %10.4f mm\n", r->base_circle_diameter);
    printf("  Outside diameter     (da) : %10.4f mm\n", r->outside_diameter);
    printf("  Root diameter        (df) : %10.4f mm\n", r->root_diameter);
    printf("  Addendum             (ha) : %10.4f mm\n", r->addendum);
    printf("  Dedendum             (hf) : %10.4f mm\n", r->dedendum);
    printf("  Whole depth          (h)  : %10.4f mm\n", r->whole_depth);
    printf("  Working depth        (hk) : %10.4f mm\n", r->working_depth);
    printf("  Clearance            (c)  : %10.4f mm\n", r->clearance);
    printf("  Circular pitch       (p)  : %10.4f mm\n", r->circular_pitch);
    printf("  Tooth thickness      (s)  : %10.4f mm\n", r->tooth_thickness);
    printf("  Base pitch           (pb) : %10.4f mm\n", r->base_pitch);
}

/* ------------------------------------------------------------------ */
int main(void) {
    printf("============================================\n");
    printf("   Involute Spur Gear Calculator\n");
    printf("============================================\n");

    /* --- Shared parameters ---------------------------------------- */
    printf("\n-- Gear Pair Configuration --\n");

    /* --- Pinion (gear 1) ------------------------------------------ */
    GearInput pinion, gear;
    collect_gear_input("Pinion (Driver)", &pinion);
    collect_gear_input("Gear   (Driven)", &gear);

    /* Validate that module and pressure angle match between the pair */
    if (fabs(pinion.module - gear.module) > 1e-9) {
        fprintf(stderr,
                "\nError: Module must be the same for both gears.\n");
        return EXIT_FAILURE;
    }
    if (fabs(pinion.pressure_angle_deg - gear.pressure_angle_deg) > 1e-9) {
        fprintf(stderr,
                "\nError: Pressure angle must be the same for both gears.\n");
        return EXIT_FAILURE;
    }

    /* --- Compute individual gear geometry ------------------------- */
    GearResults rp = compute(&pinion);
    GearResults rg = compute(&gear);

    /* --- Gear-pair metrics ---------------------------------------- */
    double center_distance = (rp.pitch_diameter + rg.pitch_diameter) / 2.0;
    double gear_ratio      = (double)gear.num_teeth / pinion.num_teeth;
    double phi             = deg_to_rad(pinion.pressure_angle_deg);

    /* Approximate contact ratio (single-pair) */
    double ra1 = rp.outside_diameter / 2.0;
    double ra2 = rg.outside_diameter / 2.0;
    double rb1 = rp.base_circle_diameter / 2.0;
    double rb2 = rg.base_circle_diameter / 2.0;
    double contact_ratio =
        (sqrt(ra1 * ra1 - rb1 * rb1)
       + sqrt(ra2 * ra2 - rb2 * rb2)
       - center_distance * sin(phi))
        / rp.base_pitch;

    /* --- Output --------------------------------------------------- */
    print_results("Pinion", &rp);
    print_results("Gear",   &rg);

    printf("\n--- Gear Pair Summary ---\n");
    printf("  Center distance      (a)  : %10.4f mm\n", center_distance);
    printf("  Gear ratio           (i)  : %10.4f\n",    gear_ratio);
    printf("  Contact ratio        (mc) : %10.4f\n",    contact_ratio);

    if (contact_ratio < 1.0) {
        printf("  WARNING: contact ratio < 1 — gear mesh will not be continuous.\n");
    }

    printf("\n");
    return EXIT_SUCCESS;
}
