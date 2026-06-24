#pragma once

#include <cmath>
#include <vector>
#include "../core/pmath/Utils.h"

namespace objects {
	struct Torus
	{
		std::vector<float> vertices;
		std::vector<unsigned int> indices;

		Torus(float R, float r, int alphaAcc, int betaAcc)
		{
			for (int i = 0; i <= alphaAcc; i++)
			{
				float u = (float)i / alphaAcc;
				float alpha = u * 2.0f * pmath::PI;

				for (int j = 0; j <= betaAcc; j++)
				{
					float v = (float)j / betaAcc;
					float beta = v * 2.0f * pmath::PI;

					float x = (R + r * std::cos(alpha)) * std::cos(beta);
					float y = (R + r * std::cos(alpha)) * std::sin(beta);
					float z = r * std::sin(alpha);

					vertices.push_back(x);
					vertices.push_back(y);
					vertices.push_back(z);
					vertices.push_back(u);
					vertices.push_back(v);
				}
			}

			int stride = betaAcc + 1;
			for (int i = 0; i < alphaAcc; i++)
				for (int j = 0; j < betaAcc; j++)
				{
					int current       = i * stride + j;
					int nextAlpha     = (i + 1) * stride + j;
					int nextBeta      = i * stride + (j + 1);
					int nextAlphaBeta = (i + 1) * stride + (j + 1);

					indices.push_back(current);
					indices.push_back(nextAlpha);
					indices.push_back(nextBeta);

					indices.push_back(nextAlpha);
					indices.push_back(nextAlphaBeta);
					indices.push_back(nextBeta);
				}
		}
	};
}



