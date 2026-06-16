#pragma once

#include "hittable.h"
#include "vec3.h"

class sphere : public hittable {
public:
	sphere(const point3& center, double radius) : center(center), radius(std::fmax(0, radius)) {}
	
	bool hit(const ray& r, double ray_tmin, double ray_tmax, hit_record& rec) const override {
		vec3 oToC = center - r.origin();

		// a = direction dot direction
		double a = r.direction().length_squared();
		// let b = 2h
		// b = 2*rayDirection dot the rayorigin to center of sphere
		double h = dot(r.direction(), oToC);
		double c = oToC.length_squared() - radius * radius;


		double discriminant = h * h - a * c;
		if (discriminant < 0) {
			return false;
		}

		double sqrtd = std::sqrt(discriminant);

		// Find the nearest root that lies in the acceptable range
		double root = (h - sqrtd) / a;

		if (root <= ray_tmin || root >= ray_tmax) {
			root = (h + sqrtd) / a;
			if (root <= ray_tmin || ray_tmax <= root) {
				return false;
			}
		}

		rec.t = root;
		rec.p = r.at(rec.t);
		vec3 outward_normal = (rec.p - center) / radius;
		rec.set_face_normal(r, outward_normal);

		return true;


	}


private:
	point3 center;
	double radius;
};