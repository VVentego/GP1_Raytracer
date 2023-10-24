//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Math.h"
#include "Matrix.h"
#include "Material.h"
#include "Scene.h"
#include "Utils.h"
#include <execution>

#define PARALLEL_EXECUTION

using namespace dae;

Renderer::Renderer(SDL_Window * pWindow) :
	m_pWindow(pWindow),
	m_pBuffer(SDL_GetWindowSurface(pWindow))
{
	//Initialize
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);
	m_pBufferPixels = static_cast<uint32_t*>(m_pBuffer->pixels);
}

void Renderer::Render(Scene* pScene) const
{
	Camera& camera = pScene->GetCamera();
	Matrix cameraToWorld = camera.CalculateCameraToWorld();
	
	const float aspectRatio = m_Width / static_cast<float>(m_Height);

	const float fovAngle = camera.fovAngle * TO_RADIANS;
	const float fov = tan(camera.fovAngle / 2.f);

#if defined(PARALLEL_EXECUTION)
	//Parallel logic
	const uint32_t amountOfPixels{ uint32_t(m_Width * m_Height) };
	std::vector<uint32_t> pixelIndices{};

	pixelIndices.reserve(amountOfPixels);
	for (uint32_t index{}; index < amountOfPixels; ++index) pixelIndices.emplace_back(index);

	std::for_each(std::execution::par, pixelIndices.begin(), pixelIndices.end(), [&](int i)
		{
			RenderPixel(pScene, i, fov, aspectRatio, cameraToWorld, camera.origin);
		});
#else
	//Synchronous logic
	const uint32_t amountOfPixels{ uint32_t(m_Width * m_Height) };

	for (uint16_t pixelIndex{}; pixelIndex < amountOfPixels; pixelIndex++)
	{
		RenderPixel(pScene, pixelIndex, fov, aspectRatio, cameraToWorld, camera.origin);
	}
#endif
	//@END
	//Update SDL Surface
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::RenderPixel(Scene* pScene, uint32_t pixelIndex, float fov, float aspectRatio, const Matrix cameraToWorld, const Vector3 cameraOrigin) const
{
	auto materials{ pScene->GetMaterials() };
	auto& lights = pScene->GetLights();

	const uint32_t px{ pixelIndex % m_Width }, py{ pixelIndex / m_Width };

	float rx{ px + .5f }, ry{ py + .5f };
	float cx{ (2 * (rx / float(m_Width)) - 1) * aspectRatio * fov };
	float cy{ (1 - (2 * (ry / float(m_Height)))) * fov };

			Vector3 rayDirection{ 0, 0, 1.f };

			float min{ 0.00001f };
			float max{ FLT_MAX };

			rayDirection.x = cx;
			rayDirection.y = cy;
			rayDirection.z = 1.f;

			rayDirection = cameraToWorld.TransformVector(rayDirection);
			rayDirection.Normalize();
			//Transform ray direction by transformVector on the camera matrix
			Ray viewRay{ cameraOrigin , rayDirection };

			ColorRGB finalColor{};

			HitRecord closestHit{};

			pScene->GetClosestHit(viewRay, closestHit);

			if (closestHit.didHit == true)
			{
				for (Light const &l : lights)
				{
					Vector3 lightDirection = LightUtils::GetDirectionToLight(l, closestHit.origin);
					const float lightOffset{ .01f };

					Ray lightRay{ closestHit.origin + closestHit.normal * lightOffset, lightDirection.Normalized(), .0001f, lightDirection.Magnitude() };

					if (pScene->DoesHit(lightRay) == false && m_ShadowsEnabled == true)
					{
						float lambertCosLaw = Vector3::Dot(closestHit.normal, lightRay.direction);
						switch (m_CurrentLightingMode)
						{
						case (LightingMode::ObservedArea):
							if (lambertCosLaw > 0) finalColor += ColorRGB{ lambertCosLaw, lambertCosLaw, lambertCosLaw };
							break;
						case(LightingMode::Radiance):
							if (lambertCosLaw > 0) finalColor += LightUtils::GetRadiance(l, closestHit.origin) * lambertCosLaw;
							break;
						case (LightingMode::BDRF):
							if (lambertCosLaw > 0) finalColor += materials[closestHit.materialIndex]->Shade(closestHit, lightDirection.Normalized(), -viewRay.direction.Normalized());
							break;
						case (LightingMode::Combined):
							if (lambertCosLaw > 0) finalColor += materials[closestHit.materialIndex]->Shade(closestHit, lightDirection.Normalized(), -viewRay.direction.Normalized()) * LightUtils::GetRadiance(l, closestHit.origin) * lambertCosLaw;
							break;
						}
					}

					else if (m_ShadowsEnabled == false)
					{
						float lambertCosLaw = Vector3::Dot(closestHit.normal, lightRay.direction);
						switch (m_CurrentLightingMode)
						{
						case (LightingMode::ObservedArea):
							if (lambertCosLaw > 0) finalColor += ColorRGB{ lambertCosLaw, lambertCosLaw, lambertCosLaw };
							break;
						case(LightingMode::Radiance):
							if (lambertCosLaw > 0) finalColor += LightUtils::GetRadiance(l, closestHit.origin) * lambertCosLaw;
							break;
						case (LightingMode::BDRF):
							if (lambertCosLaw > 0) finalColor += materials[closestHit.materialIndex]->Shade(closestHit, lightDirection.Normalized(), -viewRay.direction.Normalized());
							break;
						case (LightingMode::Combined):
							if (lambertCosLaw > 0) finalColor += materials[closestHit.materialIndex]->Shade(closestHit, lightDirection.Normalized(), -viewRay.direction.Normalized()) * LightUtils::GetRadiance(l, closestHit.origin) * lambertCosLaw;
							break;
						}
					}
				}
			}

			//Update Color in Buffer
			finalColor.MaxToOne();

			m_pBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBuffer->format,
				static_cast<uint8_t>(finalColor.r * 255),
				static_cast<uint8_t>(finalColor.g * 255),
				static_cast<uint8_t>(finalColor.b * 255));
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBuffer, "RayTracing_Buffer.bmp");
}

void Renderer::CycleLightingMode()
{
	if (static_cast<int>(m_CurrentLightingMode) < 3)
	{
		m_CurrentLightingMode = static_cast<LightingMode>(++m_CurrentLightingModeInt);
	}

	else
	{
		m_CurrentLightingModeInt = 0;
		m_CurrentLightingMode = static_cast<LightingMode>(m_CurrentLightingModeInt);
	}
}

void Renderer::ToggleShadows()
{
	m_ShadowsEnabled = !m_ShadowsEnabled;
}
