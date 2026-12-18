import * as THREE from 'three';
import { GLTFLoader } from 'https://cdn.jsdelivr.net/npm/three@0.180.0/examples/jsm/loaders/GLTFLoader.js';
import { OrbitControls } from 'https://cdn.jsdelivr.net/npm/three@0.180.0/examples/jsm/controls/OrbitControls.js';

const viewer = document.querySelector('#viewer');
const status = document.querySelector('#status');
const controlsPanel = document.querySelector('#finger-controls');
const controlsCard = document.querySelector('#controls');
const showControlsButton = document.querySelector('#show-controls');

const scene = new THREE.Scene();
scene.background = new THREE.Color('#151922');

const camera = new THREE.PerspectiveCamera(35, innerWidth / innerHeight, 0.01, 1000);
const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.setSize(innerWidth, innerHeight);
renderer.outputColorSpace = THREE.SRGBColorSpace;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.15;
viewer.appendChild(renderer.domElement);

scene.add(new THREE.HemisphereLight(0xffffff, 0x46506a, 2.2));
const keyLight = new THREE.DirectionalLight(0xffffff, 2.3);
keyLight.position.set(4, 6, 8);
scene.add(keyLight);
const fillLight = new THREE.DirectionalLight(0x9bbcff, 0.8);
fillLight.position.set(-5, 2, -4);
scene.add(fillLight);

const orbit = new OrbitControls(camera, renderer.domElement);
orbit.enableDamping = true;
orbit.dampingFactor = 0.07;
let homeCameraPosition = null;
let homeTarget = null;

document.querySelector('#hide-controls').addEventListener('click', () => {
  controlsCard.hidden = true;
  showControlsButton.hidden = false;
});
showControlsButton.addEventListener('click', () => {
  controlsCard.hidden = false;
  showControlsButton.hidden = true;
});
document.querySelector('#center-hand').addEventListener('click', () => {
  if (!homeCameraPosition || !homeTarget) return;
  camera.position.copy(homeCameraPosition);
  orbit.target.copy(homeTarget);
  orbit.update();
});

// Joint order runs from the palm toward each fingertip. Angles are local X rotations.
const fingers = {
  Thumb: [
    ['Thumb_CMC', 24],
    ['Thumb_MCP', 32],
    ['Thumb_IP', 38],
  ],
  Index: [
    ['Index_MCP', 28],
    ['Index_PIP', 62],
    ['Index_DIP', 38],
  ],
  Middle: [
    ['Middle_MCP', 28],
    ['Middle_PIP', 62],
    ['Middle_DIP', 38],
  ],
  Ring: [
    ['Ring_MCP', 28],
    ['Ring_PIP', 62],
    ['Ring_DIP', 38],
  ],
  Pinky: [
    ['Pinky_MCP', 28],
    ['Pinky_PIP', 62],
    ['Pinky_DIP', 38],
  ],
};

const joints = new Map();

function updateFinger(name, amount) {
  const entries = fingers[name];
  for (const [jointName, maxDegrees] of entries) {
    const joint = joints.get(jointName);
    if (!joint) continue;
    const delta = new THREE.Quaternion().setFromAxisAngle(
      new THREE.Vector3(1, 0, 0),
      THREE.MathUtils.degToRad(maxDegrees * amount),
    );
    joint.quaternion.copy(joint.userData.restQuaternion).multiply(delta);
  }
}

function makeFingerControl(name) {
  const row = document.createElement('label');
  row.className = 'finger';
  row.innerHTML = `<span>${name}</span><input type="range" min="0" max="100" value="0" aria-label="${name} curl"><output>0%</output>`;
  const slider = row.querySelector('input');
  const output = row.querySelector('output');
  slider.addEventListener('input', () => {
    const amount = Number(slider.value) / 100;
    output.value = `${slider.value}%`;
    updateFinger(name, amount);
  });
  controlsPanel.appendChild(row);
}

document.querySelector('#reset').addEventListener('click', () => {
  for (const row of controlsPanel.querySelectorAll('.finger')) {
    const slider = row.querySelector('input');
    slider.value = '0';
    row.querySelector('output').value = '0%';
  }
  for (const name of Object.keys(fingers)) updateFinger(name, 0);
});

new GLTFLoader().load(
  './hand-2k-armature.glb',
  (gltf) => {
    const hand = gltf.scene;
    scene.add(hand);

    for (const entries of Object.values(fingers)) {
      for (const [jointName] of entries) {
        const joint = hand.getObjectByName(jointName);
        if (joint) {
          joint.userData.restQuaternion = joint.quaternion.clone();
          joints.set(jointName, joint);
        }
      }
    }

    const missing = Object.values(fingers).flat().map(([name]) => name).filter((name) => !joints.has(name));
    if (missing.length) {
      status.textContent = `Missing rig joints: ${missing.join(', ')}`;
      return;
    }

    for (const name of Object.keys(fingers)) makeFingerControl(name);

    const bounds = new THREE.Box3().setFromObject(hand);
    const center = bounds.getCenter(new THREE.Vector3());
    const size = bounds.getSize(new THREE.Vector3()).length();
    hand.position.sub(center);
    camera.position.set(0, 0, Math.max(size * 1.8, 2));
    camera.near = Math.max(size / 1000, 0.001);
    camera.far = Math.max(size * 20, 100);
    camera.updateProjectionMatrix();
    orbit.target.set(0, 0, 0);
    orbit.minDistance = Math.max(size * 0.04, 0.02);
    orbit.maxDistance = size * 12;
    orbit.update();
    homeCameraPosition = camera.position.clone();
    homeTarget = orbit.target.clone();
    status.textContent = 'Ready';
  },
  undefined,
  (error) => {
    console.error(error);
    status.textContent = 'Could not load hand-2k-armature.glb';
  },
);

function resize() {
  camera.aspect = innerWidth / innerHeight;
  camera.updateProjectionMatrix();
  renderer.setSize(innerWidth, innerHeight);
}
addEventListener('resize', resize);

renderer.setAnimationLoop(() => {
  orbit.update();
  renderer.render(scene, camera);
});
