#version 330 core
out vec4 FragColor;
in vec2 uv;
uniform vec4 points[256];
uniform float n;
uniform float zoom;
uniform float angle;
uniform float frequency;
void main()
{
  float amp = 0.;
  float d;
  float k = 1.;
  float phaseShift;
  int size = 1; //size must be even
  int sampleCount = size * size;
  vec2 sampleOffset;
  int corner = sampleCount / 2;
  const float smoothingDistance = 0.01;
  for (int j = -corner; j < corner + 1; j++) {
    float t = 0;
    sampleOffset = vec2(smoothingDistance * (j % size), smoothingDistance * (j / size));
    for (int i = 0; i < n; i++) {
      d = distance(uv * zoom, points[i].xy + sampleOffset);
      if (d < 0.01 * zoom)
      {
        k = 0.;
        break;
      }
      phaseShift = points[i].w * sin(angle) * frequency;
      t += sin(d * frequency + phaseShift) * points[i].z;
    }
    amp += t / sampleCount;
  }
  amp = abs(amp);
  float deAmp = sqrt(n);
  FragColor = vec4(amp * k / deAmp, -amp * k / deAmp, 1. - k, 1.0);
}
