#version 120

uniform mat4 P;
uniform mat4 MV;
uniform mat4 MVit;

attribute vec4 aPos;
attribute vec3 aNor;

varying vec3 fragPos;
varying vec3 fragNor;

void main()
{
    vec4 posCam = MV * aPos;
    fragPos = vec3(posCam);
    fragNor = vec3(MVit * vec4(aNor, 0.0));
    gl_Position = P * posCam;
}