#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>

#include "Math.h"
#include "Timer.h"

namespace dae
{
	struct Camera
	{
		Camera() = default;

		Camera(const Vector3& _origin, float _fovAngle):
			origin{_origin},
			fovAngle{_fovAngle}
		{
		}


		Vector3 origin{};
		float fovAngle{ 45.f };
		const float fieldOfView{ tanf(fovAngle / 2.f) };

		bool foVChanged{ false };

		Vector3 forward{Vector3::UnitZ};
		Vector3 up{Vector3::UnitY};
		Vector3 right{Vector3::UnitX};

		float totalPitch{0.f};
		float totalYaw{0.f};

		Matrix cameraToWorld{};


		Matrix CalculateCameraToWorld()
		{
			//todo: W2
			Vector3 a{ cosf(totalPitch), 0.f, sinf(totalPitch) },
				b{ sinf(totalPitch) * sinf(totalYaw), cosf(totalYaw), -sinf(totalYaw) * cosf(totalPitch) },
				c{ -cosf(totalYaw) * sinf(totalPitch), sinf(totalYaw), cosf(totalYaw) * cosf(totalPitch) },
				t{ forward + up + right };
			
			a.Normalize();
			b.Normalize();
			c.Normalize();

			return { a, b, c, t };
		}

		void Update(Timer* pTimer)
		{
			const float deltaTime = pTimer->GetElapsed();

			cameraToWorld = CalculateCameraToWorld();

			//Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);


			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);

			//todo: W2
			if (foVChanged == true)
			{
				foVChanged = false;
			}
			//assert(false && "Not Implemented Yet");
		}
	};
}
