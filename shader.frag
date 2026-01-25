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
  for (int i = 0; i < n; i++) {
    d = distance(uv * zoom, points[i].xy);
    if (d < 0.01 * zoom)
    {
      k = 0.;
      break;
    }
    phaseShift = points[i].w * sin(angle) * frequency;
    amp += sin(d * frequency + phaseShift) * points[i].z;
  }
  FragColor = vec4(amp * k / n, -amp * k / n, 1. - k, 1.0);
}
