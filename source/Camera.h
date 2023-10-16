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
		float fieldOfView{ tanf((fovAngle * static_cast<float>(M_PI) / 180.f) / 2.f) };

		bool foVChanged{ false };

		Vector3 forward{Vector3::UnitZ};
		Vector3 up{Vector3::UnitY};
		Vector3 right{Vector3::UnitX};

		float totalPitch{0.f};
		float totalYaw{0.f};
		float totalRoll{0.f};
		const float rotationStepSize{ .05f };
		const float movementStepSize{ .5f };
		const float foVStepSize{ 2.f };
		const float foVMax{ 90.f };
		const float foVMin{ 45.f };
		Matrix cameraToWorld{};


		Matrix CalculateCameraToWorld()
		{
			//todo: W2
			/*Matrix rotY = {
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
			};*/

			Matrix McROT = Matrix::CreateRotation(totalPitch, totalYaw, totalRoll);

			forward = McROT.TransformVector(Vector3::UnitZ);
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

			if (pKeyboardState[SDL_SCANCODE_A])
			{
				origin -= right * (deltaTime + movementStepSize);
			}
			if (pKeyboardState[SDL_SCANCODE_D])
			{
				origin += right * (deltaTime + movementStepSize);
			}
			if(pKeyboardState[SDL_SCANCODE_W])
			{
				origin += forward * (deltaTime + movementStepSize);
			}
			if (pKeyboardState[SDL_SCANCODE_S])
			{
				origin -= forward * (deltaTime + movementStepSize);
			}
			/*if (pKeyboardState[SDL_SCANCODE_Q])
			{
				totalRoll -= rotationStepSize;
			}
			if (pKeyboardState[SDL_SCANCODE_E])
			{
				totalRoll += rotationStepSize;
			}*/

			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);
			if (mouseState == SDL_BUTTON(1) && mouseX > 0)
			{
				totalYaw += rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseX < 0)
			{
				totalYaw -= rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseY > 0)
			{
				totalPitch -= rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(1) && mouseY < 0)
			{
				totalPitch += rotationStepSize;
			}
			if (mouseState == SDL_BUTTON(2) && mouseY > 0)
			{
				fovAngle += foVStepSize;
				fieldOfView = tanf((fovAngle * static_cast<float>(M_PI) / 180.f) / 2.f);

				if (fovAngle > foVMax)
				{
					fovAngle = foVMax;
				}
			}
			if (mouseState == SDL_BUTTON(2) && mouseY < 0)
			{
				fovAngle -= foVStepSize;
				fieldOfView = tanf((fovAngle * static_cast<float>(M_PI) / 180.f) / 2.f);

				if (fovAngle < foVMin)
				{
					fovAngle = foVMin;
				}
			}
			//assert(false && "Not Implemented Yet");
		}
	};
}
