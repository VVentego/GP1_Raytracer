#pragma once
#include <cassert>
#include <fstream>
#include "Math.h"
#include "DataTypes.h"

namespace dae
{
	namespace GeometryUtils
	{
#pragma region Sphere HitTest
		//SPHERE HIT-TESTS
		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const float A{Vector3::Dot(ray.direction, ray.direction)}, 
				const B{Vector3::Dot(ray.direction * 2, ray.origin - sphere.origin)},
				const C{Vector3::Dot((ray.origin - sphere.origin), (ray.origin - sphere.origin)) - (sphere.radius * sphere.radius)};

			const float discriminant = B * B - 4 * (A * C);

			//todo W1
			//assert(false && "No Implemented Yet!");
			if (discriminant > 0)
			{
				if (discriminant > ray.min && discriminant < ray.max)
				{
				Vector3 L{ sphere.origin - ray.origin }, odR{ Vector3::Reject(L, ray.direction) };
					const float tCA{ Vector3::Dot(L, ray.direction) }, const od{ odR.Normalize() },
						const tHC{sqrtf(sphere.radius * sphere.radius - od * od)};
					const float t0{ tCA - tHC };

					if (t0 > ray.min && t0 < ray.max)
					{
						if (ignoreHitRecord == false && t0 < hitRecord.t)
						{
							{
								const Vector3 &intersectionPoint{ ray.origin + (t0 * ray.direction) };
								hitRecord.origin = intersectionPoint;
								hitRecord.didHit = true;
								hitRecord.materialIndex = sphere.materialIndex;
								hitRecord.normal = (hitRecord.origin - sphere.origin) / sphere.radius;
								hitRecord.t = t0;
								return true;
							}
						}

						if (ignoreHitRecord == true)
						{
							return true;
						}
					}
				}
			}
			return false;
		}

		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Sphere(sphere, ray, temp, true);
		}
#pragma endregion
#pragma region Plane HitTest
		//PLANE HIT-TESTS
		inline bool HitTest_Plane(const Plane& plane, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			//todo W1
			const float t = Vector3::Dot((plane.origin - ray.origin), plane.normal) / (Vector3::Dot(ray.direction, plane.normal));

			if (t > ray.min && t < ray.max)
			{
				if (ignoreHitRecord == false && t < hitRecord.t)
				{
					Vector3 intersectionPoint = ray.origin + (Vector3::Dot((plane.origin - ray.origin), plane.normal) / Vector3::Dot(ray.direction, plane.normal)) * ray.direction;

					hitRecord.didHit = true;
					hitRecord.origin = intersectionPoint;
					hitRecord.materialIndex = plane.materialIndex;
					hitRecord.normal = plane.normal;
					hitRecord.t = t;
					return true;
				}
				if (ignoreHitRecord == true)
				{
					return true;
				}
			}

			return false;
		}

		inline bool HitTest_Plane(const Plane& plane, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Plane(plane, ray, temp, true);
		}
#pragma endregion
#pragma region Triangle HitTest
		//TRIANGLE HIT-TESTS
		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			//todo W5
			const Vector3 &a{ triangle.v1 - triangle.v0 };
			const Vector3 &b{ triangle.v2 - triangle.v0 };

			//const Vector3 &normal{ Vector3::Cross(a,b) };

			const float nDotV{ Vector3::Dot(triangle.normal, ray.direction) };

			if (AreEqual(nDotV, 0)) return false;

			const float t { Vector3::Dot((triangle.v0 - ray.origin), triangle.normal) / Vector3::Dot(ray.direction, triangle.normal)};

			if (t < ray.min || t > ray.max) return false;

			const Vector3 &P{ ray.origin + ray.direction * t };

			Vector3 e{ triangle.v1 - triangle.v0 };
			Vector3 p2{ P - triangle.v0 };

			if (Vector3::Dot(Vector3::Cross(e, p2), triangle.normal) < 0) return false;

			e = triangle.v2 - triangle.v1;
			p2 = P - triangle.v1;

			if (Vector3::Dot(Vector3::Cross(e, p2), triangle.normal) < 0) return false;

			e = triangle.v0 - triangle.v2;
			p2 = P - triangle.v2;

			if (Vector3::Dot(Vector3::Cross(e, p2), triangle.normal) < 0) return false;

			switch (triangle.cullMode)
			{
				case TriangleCullMode::BackFaceCulling:
					if (nDotV > 0 && t < hitRecord.t)
					{
						if (ignoreHitRecord) return true;

						hitRecord.didHit = true;
						hitRecord.origin = P;
						hitRecord.materialIndex = triangle.materialIndex;
						hitRecord.normal = triangle.normal;
						hitRecord.t = t;
						return true;
					}
					break;
				case TriangleCullMode::FrontFaceCulling:
					if (nDotV < 0 && t < hitRecord.t)
					{
						if (ignoreHitRecord) return true;

						hitRecord.didHit = true;
						hitRecord.origin = P;
						hitRecord.materialIndex = triangle.materialIndex;
						hitRecord.normal = triangle.normal;
						hitRecord.t = t;
						return true;
					}
					break;
				case TriangleCullMode::NoCulling:
					if (t < hitRecord.t)
					{
						if (ignoreHitRecord) return true;

						hitRecord.didHit = true;
						hitRecord.origin = P;
						hitRecord.materialIndex = triangle.materialIndex;
						hitRecord.normal = triangle.normal;
						hitRecord.t = t;
						return true;
					}
					break;
			}
			return false;
		}

		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Triangle(triangle, ray, temp, true);
		}
#pragma endregion
#pragma region TriangeMesh HitTest
		inline bool SlabTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			float tx1 = (mesh.transformedMinAABB.x - ray.origin.x) / ray.direction.x;
			float tx2 = (mesh.transformedMaxAABB.x - ray.origin.x) / ray.direction.x;

			float tmin = std::min(tx1, tx2);
			float tmax = std::max(tx1, tx2);

			float ty1 = (mesh.transformedMinAABB.y - ray.origin.y) / ray.direction.y;
			float ty2 = (mesh.transformedMaxAABB.y - ray.origin.y) / ray.direction.y;

			tmin = std::max(tmin, std::min(ty1, ty2));
			tmax = std::min(tmax, std::max(ty1, ty2));

			float tz1 = (mesh.transformedMinAABB.z - ray.origin.z) / ray.direction.z;
			float tz2 = (mesh.transformedMaxAABB.z - ray.origin.z) / ray.direction.z;

			tmin = std::max(tmin, std::min(tz1, tz2));
			tmax = std::min(tmax, std::max(tz1, tz2));

			return tmax > 0 && tmax >= tmin;
		}

		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			//todo W5
			//if (!SlabTest_TriangleMesh(mesh, ray))
			//{
			//	return false;
			//}

			for (int i{}; i < int(mesh.indices.size()); i += 3)
			{
				const int iDx1{ mesh.indices[i] },
					iDx2{ mesh.indices[i + 1] },
					iDx3{ mesh.indices[i + 2] };

				Triangle triangle( mesh.positions[iDx1], mesh.positions[iDx2], mesh.positions[iDx3], mesh.normals[i / 3] );
				triangle.materialIndex = mesh.materialIndex;

				if (HitTest_Triangle(triangle, ray, hitRecord, ignoreHitRecord) == true)
					return true;
			}

			return false;
		}

		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_TriangleMesh(mesh, ray, temp, true);
		}
#pragma endregion
	}

	namespace LightUtils
	{
		//Direction from target to light
		inline Vector3 GetDirectionToLight(const Light& light, const Vector3 origin)
		{
			//todo W3
			switch (light.type)
			{
			case LightType::Directional:
				return { light.direction * FLT_MAX - origin };
				break;
			case LightType::Point:
				return { light.origin - origin };
				break;
			}
		}

		inline ColorRGB GetRadiance(const Light& light, const Vector3& target)
		{
			//todo W3
			ColorRGB finalColor{};
			switch (light.type)
			{
			case LightType::Directional:
				finalColor = light.color * light.intensity;
				break;
			case LightType::Point:
				Vector3 directionVector = light.origin - target;

				finalColor = light.color * (light.intensity / Vector3::Dot(directionVector, directionVector));
			}
			return finalColor;
		}
	}

	namespace Utils
	{
		//Just parses vertices and indices
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ(const std::string& filename, std::vector<Vector3>& positions, std::vector<Vector3>& normals, std::vector<int>& indices)
		{
			std::ifstream file(filename);
			if (!file)
				return false;

			std::string sCommand;
			// start a while iteration ending when the end of file is reached (ios::eof)
			while (!file.eof())
			{
				//read the first word of the string, use the >> operator (istream::operator>>) 
				file >> sCommand;
				//use conditional statements to process the different commands	
				if (sCommand == "#")
				{
					// Ignore Comment
				}
				else if (sCommand == "v")
				{
					//Vertex
					float x, y, z;
					file >> x >> y >> z;
					positions.push_back({ x, y, z });
				}
				else if (sCommand == "f")
				{
					float i0, i1, i2;
					file >> i0 >> i1 >> i2;

					indices.push_back((int)i0 - 1);
					indices.push_back((int)i1 - 1);
					indices.push_back((int)i2 - 1);
				}
				//read till end of line and ignore all remaining chars
				file.ignore(1000, '\n');

				if (file.eof()) 
					break;
			}

			//Precompute normals
			for (uint64_t index = 0; index < indices.size(); index += 3)
			{
				uint32_t i0 = indices[index];
				uint32_t i1 = indices[index + 1];
				uint32_t i2 = indices[index + 2];

				Vector3 edgeV0V1 = positions[i1] - positions[i0];
				Vector3 edgeV0V2 = positions[i2] - positions[i0];
				Vector3 normal = Vector3::Cross(edgeV0V1, edgeV0V2);

				if(isnan(normal.x))
				{
					int k = 0;
				}

				normal.Normalize();
				if (isnan(normal.x))
				{
					int k = 0;
				}

				normals.push_back(normal);
			}

			return true;
		}
#pragma warning(pop)
	}
}