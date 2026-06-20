#pragma once

#include "rtweekend.h"
#include "hittable.h"

class material {
public:
	virtual ~material() = default;

	virtual bool scatter(
		const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const {
		return false;
	}
};

class lambertian : public material {
public:
	lambertian(const color& albedo) : albedo(albedo) {}

	bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const override{
		vec3 scatter_direction = rec.normal + random_unit_vector();

		if (scatter_direction.near_zero()) {
			scatter_direction = rec.normal;
		}
		scattered = ray(rec.p, scatter_direction);
		attenuation = albedo;
		return true;
	}

private:
	color albedo;
};

class metal : public material {
public:
	metal(const color& albedo, double fuzz) : albedo(albedo), fuzz(fuzz) {}

	bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const override {
		vec3 reflected = reflect(r_in.direction(), rec.normal);
		reflected = unit_vector(reflected) + (fuzz * random_unit_vector());
		scattered = ray(rec.p, reflected);
		attenuation = albedo;
		return true;
	}
private:
	color albedo;
	double fuzz;
};

class dielectric : public material {
public:
	dielectric(double refraction_index) : refraction_index(refraction_index) {}

	// Scatter a ray through glass. Depending on the geometry the ray either REFRACTS
	// (bends through the surface, Snell's law) or REFLECTS off it like a mirror when
	// refraction is physically impossible (total internal reflection).
	bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const override {
		// Glass absorbs nothing and adds no color, so the light passes through untinted.
		attenuation = color(1.0, 1.0, 1.0);

		// etai_over_etat = (index we're leaving) / (index we're entering).
		// front_face means the ray is hitting the OUTSIDE, entering air -> glass,
		//   so the ratio is air/glass = 1.0 / refraction_index.
		// Otherwise the ray is INSIDE the glass exiting back to air, glass -> air,
		//   so the ratio is glass/air = refraction_index.
		double ri = rec.front_face ? (1.0 / refraction_index) : refraction_index;

		// refract() assumes a unit-length incoming direction, so normalize first.
		vec3 unit_direction = unit_vector(r_in.direction());

		// We need the angle the ray makes with the normal to test for total internal
		// reflection. cos(theta) comes from the dot product;
		// sin(theta) follows from the identity sin^2 + cos^2 = 1.
		double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
		double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

		// Total internal reflection: Snell's law would require sin(theta') = ri*sin(theta)
		// for the outgoing angle, but a sine can never exceed 1. When ri*sin(theta) > 1
		// there is NO valid refraction angle, so the surface acts as a perfect mirror.
		bool cannot_refract = ri * sin_theta > 1.0;
		vec3 direction;

		if (cannot_refract || reflectance(cos_theta, ri) > random_double()) {
			// No refraction possible -> bounce off the surface like metal.
			direction = reflect(unit_direction, rec.normal);
		}
		else {
			// Normal case -> bend the ray through the surface via Snell's law.
			direction = refract(unit_direction, rec.normal, ri);
		}

		scattered = ray(rec.p, direction);
		return true;
	}

private:
	// Refractive index in vacuum or air, or the ratio of the material's refractive index over
	// the refractive index of the enclosing media
	double refraction_index;

	// Schlick's approximation: real glass also reflects a fraction of light even when it
	// CAN refract, and that fraction grows as the viewing angle gets shallow (think of the
	// glare on a window seen edge-on). This returns the probability [0..1] that the ray
	// should reflect instead of refract, given the angle (via cosine) and the index ratio.
	// r0 is the reflectance at straight-on (0 degree) incidence; the pow(...,5) term ramps
	// it up toward 1.0 at grazing angles.
	static double reflectance(double cosine, double refraction_index) {
		// Use schlick's approximation for reflectance.
		auto r0 = (1 - refraction_index) / (1 + refraction_index);
		r0 = r0 * r0;
		return r0 + (1 - r0) * std::pow((1 - cosine), 5);
	}
};