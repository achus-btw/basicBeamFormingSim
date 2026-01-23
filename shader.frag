#version 330 core
out vec4 FragColor;
in vec2 uv;
uniform vec2 points[256];
uniform float n;
void main()
{
  float amp = 0.;
  float d;
  float k = 1.;
  for (int i = 0; i < n; i++) {
    d = distance(uv, points[i]) * 100;
    if (d < 0.) {
      k = 1.;
      break;
    }
    amp += sin(d);
  }
  FragColor = vec4(amp * k, -amp * k, 1. - k, 1.0);
}
