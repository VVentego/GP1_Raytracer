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
		const float fieldOfView{ tanf((fovAngle * M_PI / 180.f) / 2.f) };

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
			Matrix rotY = {
				{ cos(totalYaw), 0, -sin(totalYaw)},
				{ Vector3::UnitY },
				{ sin(totalYaw), 0 , cos(totalYaw)},
				Vector3::Zero
			};

			Matrix rotX = {
				{ Vector3::UnitX },
				{ 0, cos(totalPitch), -sin(totalPitch) },
				{ 0, sin(totalPitch), cos(totalPitch) },
				{ Vector3::Zero }
			};

			Matrix McROT = rotY * rotX;

			forward = Vector3::Cross(McROT.TransformVector(origin), Vector3::UnitZ);
			forward = forward.Normalized();
			Vector3 rightNotNormalized = Vector3::Cross(Vector3::UnitY, forward);
			right = rightNotNormalized.Normalized();
			Vector3 upNotNormalized = Vector3::Cross(forward, right);
			up = upNotNormalized.Normalized();

			return { right, up, forward, origin };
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
