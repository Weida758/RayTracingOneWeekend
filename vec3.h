#pragma once


#include <cmath>
#include <iostream>


class vec3 {
	public:
		double e[3];

		vec3() : e{ 0, 0, 0 } {}
		vec3(double e0, double e1, double e2) : e{ e0, e1, e2 } {}

		double x() const { return e[0]; }
		double y() const { return e[1]; }
		double z() const { return e[2]; }

		vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); }
		double operator[](int i) const { return e[i]; }
		double& operator[](int i) { return e[i]; }

		vec3& operator+=(const vec3& v) {
			e[0] += v.e[0];
			e[1] += v.e[1];
			e[2] += v.e[2];
			return *this;
		}

		vec3& operator*=(double t) {
			e[0] *= t;
			e[1] *= t;
			e[2] *= t;
			return *this;
		}

		vec3& operator/=(double t) {
			return *this *= 1 / t;
		}

		double length() const {
			return std::sqrt(length_squared());
		}

		double length_squared() const {
			return e[0] * e[0] + e[1] * e[1] + e[2] * e[2];
		}

		bool near_zero() const {
			// Return true if the vector is close to zero in all dimensions.
			auto s = 1e-8;
			return (std::fabs(e[0]) < s) && (std::fabs(e[1]) < s) && (std::fabs(e[2]) < s);
		}

		static vec3 random() {
			return vec3(random_double(), random_double(), random_double());
		}

		static vec3 random(double min, double max) {
			return vec3(random_double(min, max), random_double(min, max), random_double(min, max));
		}
};

using point3 = vec3;

inline std::ostream& operator<<(std::ostream& out, const vec3& v) {
	return out << v.e[0] << ' ' << v.e[1] << ' ' << v.e[2];
}

inline vec3 operator+(const vec3& u, const vec3& v) {
	return vec3(u.e[0] + v.e[0], u.e[1] + v.e[1], u.e[2] + v.e[2]);
}

inline vec3 operator-(const vec3& u, const vec3& v) {
	return vec3(u.e[0] - v.e[0], u.e[1] - v.e[1], u.e[2] - v.e[2]);
}

inline vec3 operator* (const vec3& u, const vec3& v) {
	return vec3(u.e[0] * v.e[0], u.e[1] * v.e[1], u.e[2] * v.e[2]);
}

inline vec3 operator*(double t, const vec3& v) {
	return vec3(t * v.e[0], t * v.e[1], t * v.e[2]);
}

inline vec3 operator*(const vec3& v, double t) {
	return t * v;
}

inline vec3 operator/(const vec3& v, double t) {
	return (1 / t) * v;
}

inline double dot(const vec3& u, const vec3& v) {
	return u.e[0] * v.e[0]
		+ u.e[1] * v.e[1]
		+ u.e[2] * v.e[2];
}

inline vec3 cross(const vec3& u, const vec3& v) {
	return vec3(u.e[1] * v.e[2] - u.e[2] * v.e[1],
		u.e[2] * v.e[0] - u.e[0] * v.e[2],
		u.e[0] * v.e[1] - u.e[1] * v.e[0]);
}

inline vec3 unit_vector(const vec3& v) {
	return v / v.length();
}

inline vec3 random_unit_vector() {
	while (true) {
		vec3 p = vec3::random(-1, 1);
		double lensq = p.length_squared();
		if (1e-160 < lensq && lensq <= 1 ) {
			return p / sqrt(lensq);
		}
	}
}

inline vec3 random_on_hemisphere(const vec3& normal) {
	vec3 on_unit_sphere = random_unit_vector();
	if (dot(on_unit_sphere, normal) > 0.0) {
		return on_unit_sphere;
	}
	else {
		return -on_unit_sphere;
	}
}

inline vec3 reflect(const vec3& v, const vec3& n) {
	return v - 2 * dot(v, n) * n;
}

// Snell's law: bend an incoming ray as it crosses into a new medium.
//   uv             = the incoming ray direction, ASSUMED UNIT LENGTH
//   n              = the surface normal (points against uv, toward the incoming ray)
//   etai_over_etat = ratio of refractive indices (entering medium / exiting medium)
// We build the refracted ray as two perpendicular pieces and add them back together:
// one piece lying ALONG the surface (perpendicular to n), one piece ALONG the normal.
inline vec3 refract(const vec3& uv, const vec3& n, double etai_over_etat) {
	// cos of the angle between the ray and the normal.
	// uv points INTO the surface, so -uv points back along the normal's side, and
	// dot(-uv, n) gives cos(theta). fmin(..., 1.0) clamps tiny floating-point
	// overshoots above 1.0 that would otherwise break the sqrt below.
	auto cos_theta = std::fmin(dot(-uv, n), 1.0);

	// The part of the refracted ray PERPENDICULAR to the normal (i.e. parallel to the
	// surface). (uv + cos_theta*n) is uv with its normal-component removed -> the
	// sideways part of the ray; multiplying by etai_over_etat applies Snell's bending.
	vec3 r_out_perp = etai_over_etat * (uv + cos_theta * n);

	// The part of the refracted ray ALONG the normal, pointing INTO the new medium.
	// The two pieces are perpendicular and the total ray is unit length, so
	// |perp|^2 + |parallel|^2 = 1  ->  |parallel| = sqrt(1 - |perp|^2).
	// The leading minus makes it point in the -n direction (the way the ray travels);
	// fabs guards the sqrt against a tiny negative produced by rounding.
	vec3 r_out_parallel = -std::sqrt(std::fabs(1.0 - r_out_perp.length_squared())) * n;

	// Recombine the sideways piece and the into-the-surface piece into the full bent ray.
	return r_out_perp + r_out_parallel;
}
