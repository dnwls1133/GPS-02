#version 330 core
 
 layout (location = 0) in vec3 vPos; // 위치 속성의 위치값 0
 
 void main()
 {
  gl_Position = vec4(vPos.x,vPos.y,vPos.z,1.0); // 위치 설정 
 } 