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
	auto& materials = pScene->GetMaterials();
	auto& lights = pScene->GetLights();

	for (int px{}; px < m_Width; ++px)
	{
		for (int py{}; py < m_Height; ++py)
		{
			Vector3 rayDirection{ 0, 0, 1.f };

			float min{ 0.00001f };
			float max{ FLT_MAX };

			float aspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);

			/*float gradient = px / static_cast<float>(m_Width);
			gradient += py / static_cast<float>(m_Width);
			gradient /= 2.0f;*/

			rayDirection.x = (2.f * ((static_cast<float>(px) + 0.5f) / static_cast<float>(m_Width)) - 1.f) * aspectRatio * camera.fieldOfView;
			rayDirection.y = (1.f - 2.f * ((static_cast<float>(py) + 0.5f) / static_cast<float>(m_Height))) * camera.fieldOfView;
			rayDirection.z = 1.f;

			rayDirection = camera.cameraToWorld.TransformVector(rayDirection);
			rayDirection.Normalize();
			//Transform ray direction by transformVector on the camera matrix
			Ray viewRay{ camera.origin , rayDirection };

			ColorRGB finalColor{};

			HitRecord closestHit{};

			pScene->GetClosestHit(viewRay, closestHit);

			if (closestHit.didHit == true)
			{
				for (Light l : lights)
				{
					Vector3 lightDirection = LightUtils::GetDirectionToLight(l, closestHit.origin);
					const float lightOffset{ .01f };

					Ray lightRay{ closestHit.origin + closestHit.normal * lightOffset, lightDirection.Normalized(), .0001f, lightDirection.Magnitude() };
					switch (m_CurrentLightingMode)
					{
					case (LightingMode::Combined):
						finalColor += LightUtils::GetRadiance(l, closestHit.origin) * materials[closestHit.materialIndex]->Shade() * Vector3::Dot(closestHit.normal, lightRay.direction);
						break;
					}

					if (m_ShadowsEnabled == true)
					{
						if (pScene->DoesHit(lightRay) == true)
						{
							finalColor = materials[closestHit.materialIndex]->Shade() * .5f;
						}
					}
					//else finalColor = materials[closestHit.materialIndex]->Shade();
				}
				//finalColor = { scaled_t, scaled_t, scaled_t };
			}

			//Update Color in Buffer
			finalColor.MaxToOne();

			m_pBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBuffer->format,
				static_cast<uint8_t>(finalColor.r * 255),
				static_cast<uint8_t>(finalColor.g * 255),
				static_cast<uint8_t>(finalColor.b * 255));
		}
	}

	//@END
	//Update SDL Surface
	SDL_UpdateWindowSurface(m_pWindow);
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBuffer, "RayTracing_Buffer.bmp");
}

void Renderer::CycleLightingMode()
{
	if (int(m_CurrentLightingMode) < 3)
	{
		int(m_CurrentLightingMode) + 1;
	}
	else int(m_CurrentLightingMode) = 0;
}

void Renderer::ToggleShadows()
{
	m_ShadowsEnabled = !m_ShadowsEnabled;
}
