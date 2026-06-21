
#ifndef WEBSITE_H
#define WEBSITE_H

#include <Arduino.h>

const char LoginHTML[] PROGMEM = R"WCLOCK_HTML(
<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>WordClock</title>
  <style>
    @import url("https://fonts.googleapis.com/css2?family=Roboto:wght@400;500;700&display=swap");

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
    }

    :root {
      --appbar-height: 56px;
      --card-width: 420px;
      --font-family: "Roboto", "Noto Sans", "Segoe UI", Arial, sans-serif;
      --color-text: rgba(0, 0, 0, 0.87);
      --color-text-muted: rgba(0, 0, 0, 0.54);
      --color-outline: #e0e0e0;
      --color-divider: #f5f5f5;
      --color-primary: #607d8b;
      --color-primary-dark: #546e7a;
      --color-card-border: #eeeeee;
      --color-surface: #ffffff;
      --color-bg: #ffffff;
      --color-switch-off: rgba(0, 0, 0, 0.26);
      --color-switch-on: rgba(96, 125, 139, 0.5);
      --color-disabled-bg: #e0e0e0;
      --color-disabled-surface: #f5f5f5;
      --color-disabled-text: #757575;
      --color-neutral-border: rgba(0, 0, 0, 0.26);
      --shadow-card: 0 1px 2px rgba(0, 0, 0, 0.08), 0 1px 3px rgba(0, 0, 0, 0.04);
      --wheel-height: 56px;
      --wheel-item-height: 56px;
    }

    body {
      background: var(--color-bg);
      color: var(--color-text);
      font-family: var(--font-family);
      font-size: 14px;
      font-weight: 400;
      letter-spacing: 0.25px;
      line-height: 1.43;
      min-height: 100vh;
    }

    button,
    input {
      font: inherit;
    }

    .appbar {
      align-items: center;
      background: var(--color-surface);
      display: flex;
      height: var(--appbar-height);
      justify-content: space-between;
      left: 0;
      padding: 0 12px;
      position: fixed;
      right: 0;
      top: 0;
      z-index: 100;
    }

    .appbar-slot {
      align-items: center;
      display: flex;
      min-width: 150px;
    }

    .appbar-slot.trailing {
      justify-content: flex-end;
    }

    .appbar-title {
      color: var(--color-text);
      font-family: "Roboto", sans-serif;
      font-size: 20px;
      font-weight: 700;
      letter-spacing: 0;
      line-height: normal;
    }

    .page {
      margin: 0 auto;
      max-width: calc(var(--card-width) + 24px);
      padding: calc(var(--appbar-height) + 18px) 12px 24px;
    }

    .cards {
      display: flex;
      flex-direction: column;
      gap: 12px;
      margin: 0 auto;
      max-width: var(--card-width);
      width: 100%;
    }

    .card {
      background: var(--color-surface);
      border: 1px solid var(--color-card-border);
      border-radius: 14px;
      box-shadow: var(--shadow-card);
      padding: 14px;
      transition: opacity 120ms ease;
    }

    .card.disabled {
      opacity: 0.45;
      pointer-events: none;
    }

    .card-title {
      color: var(--color-text);
      font-size: 16px;
      font-weight: 600;
      letter-spacing: 0.15px;
      margin-bottom: 12px;
    }

    .row {
      align-items: center;
      display: flex;
    }

    .row.space-between {
      justify-content: space-between;
    }

    .row.center {
      justify-content: center;
    }

    .row.gap-8 {
      gap: 8px;
    }

    .row.gap-10 {
      gap: 10px;
    }

    .row.gap-12 {
      gap: 12px;
    }

    .row.gap-16 {
      gap: 16px;
    }

    .row.wrap {
      flex-wrap: wrap;
    }

    .grow {
      flex: 1;
    }

    .info-text {
      color: var(--color-text-muted);
      font-size: 14px;
      letter-spacing: 0.25px;
      line-height: 1.4;
    }

    .divider {
      background: var(--color-divider);
      height: 1px;
      width: 100%;
    }

    .section-label {
      color: var(--color-text);
      font-size: 13px;
      font-weight: 500;
      letter-spacing: 0.1px;
    }

    .label-small {
      color: var(--color-text-muted);
      font-size: 13px;
      letter-spacing: 0.1px;
    }

    .appbar-button,
    .btn-elevated,
    .btn-outline,
    .btn-neutral,
    .btn-success-outline,
    .color-nav {
      align-items: center;
      border-radius: 8px;
      cursor: pointer;
      display: inline-flex;
      font-size: 14px;
      font-weight: 500;
      letter-spacing: 0.1px;
      gap: 8px;
      justify-content: center;
      transition: background-color 120ms ease, border-color 120ms ease, color 120ms ease, box-shadow 120ms ease;
      user-select: none;
      white-space: nowrap;
    }

    .appbar-button {
      background: #ffffff;
      border: 1px solid var(--color-outline);
      color: var(--color-text);
      height: 36px;
      min-width: 64px;
      padding: 0 12px;
      border-radius: 10px;
    }

    .appbar-button svg,
    .btn-elevated svg,
    .btn-outline svg,
    .color-nav svg {
      display: block;
      flex: 0 0 auto;
      height: 20px;
      width: 20px;
    }

    .btn-elevated {
      background: var(--color-primary);
      border: 0;
      color: #ffffff;
      height: 40px;
      padding: 0 16px;
    }

    .btn-elevated:hover:not(:disabled) {
      background: var(--color-primary-dark);
    }

    .btn-outline {
      background: transparent;
      border: 1px solid #9e9e9e;
      color: var(--color-text);
      height: 40px;
      padding: 0 16px;
    }

    .btn-neutral {
      background: #ffffff;
      border: 1px solid var(--color-neutral-border);
      color: var(--color-text);
      height: 40px;
      padding: 0 16px;
    }

    .btn-success-outline {
      background: #ffffff;
      border: 1px solid #2e7d32;
      color: #2e7d32;
      height: 40px;
      padding: 0 16px;
    }

    .color-nav {
      background: transparent;
      border: 0;
      border-radius: 999px;
      color: var(--color-text);
      flex: 0 0 auto;
      height: 40px;
      padding: 0;
      width: 40px;
    }

    .btn-outline:hover:not(:disabled),
    .btn-neutral:hover:not(:disabled),
    .btn-success-outline:hover:not(:disabled),
    .appbar-button:hover:not(:disabled),
    .color-nav:hover:not(:disabled) {
      background: rgba(0, 0, 0, 0.04);
    }

    .btn-elevated:active:not(:disabled),
    .btn-outline:active:not(:disabled),
    .btn-neutral:active:not(:disabled),
    .btn-success-outline:active:not(:disabled),
    .appbar-button:active:not(:disabled),
    .color-nav:active:not(:disabled) {
      box-shadow: inset 0 0 0 999px rgba(0, 0, 0, 0.03);
    }

    .btn-elevated:disabled,
    .btn-outline:disabled,
    .btn-neutral:disabled,
    .btn-success-outline:disabled,
    .appbar-button:disabled,
    .color-nav:disabled {
      cursor: default;
    }

    .btn-elevated:disabled {
      background: var(--color-disabled-bg);
      border-color: transparent;
      color: var(--color-disabled-text);
    }

    .btn-outline:disabled,
    .btn-neutral:disabled,
    .btn-success-outline:disabled {
      background: var(--color-disabled-surface);
      border-color: var(--color-outline);
      color: #9e9e9e;
    }

    .appbar-button:disabled,
    .color-nav:disabled {
      color: #9e9e9e;
    }

    .appbar-button.power-on .icon-stroke {
      stroke: #ef4444;
    }

    .appbar-button.power-off .icon-stroke {
      stroke: #22c55e;
    }

    .appbar-button.apply-button .icon-stroke {
      stroke: #000000;
    }

    .icon-only {
      background: transparent;
      border: 0;
      border-radius: 999px;
      min-width: 50px;
      padding: 0;
      width: 50px;
    }

    .hidden {
      display: none !important;
    }

    .text-field-wrap {
      margin-bottom: 8px;
      position: relative;
    }

    .text-field {
      background: transparent;
      border: 1px solid #9e9e9e;
      border-radius: 4px;
      color: var(--color-text);
      font-size: 16px;
      font-weight: 400;
      letter-spacing: 0.15px;
      outline: none;
      padding: 16px 12px 8px;
      width: 100%;
    }

    .text-field:focus {
      border-color: var(--color-primary);
      border-width: 2px;
      padding: 15px 11px 7px;
    }

    .text-field-label {
      background: var(--color-surface);
      color: #757575;
      font-size: 16px;
      letter-spacing: 0.15px;
      left: 12px;
      padding: 0 4px;
      pointer-events: none;
      position: absolute;
      top: 50%;
      transform: translateY(-50%);
      transition: top 120ms ease, font-size 120ms ease, color 120ms ease;
    }

    .text-field:focus + .text-field-label,
    .text-field:not(:placeholder-shown) + .text-field-label {
      color: var(--color-primary);
      font-size: 12px;
      letter-spacing: 0.4px;
      top: 0;
    }

    .slider-row {
      align-items: center;
      display: flex;
      gap: 6px;
    }

    .slider {
      -webkit-appearance: none;
      appearance: none;
      background: linear-gradient(to right, var(--color-primary) var(--slider-progress, 70%), #e0e0e0 var(--slider-progress, 70%));
      border-radius: 2px;
      flex: 1;
      height: 4px;
      outline: none;
    }

    .slider::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      background: var(--color-primary);
      border-radius: 50%;
      box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
      cursor: pointer;
      height: 20px;
      width: 20px;
    }

    .slider::-moz-range-thumb {
      background: var(--color-primary);
      border: 0;
      border-radius: 50%;
      box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
      cursor: pointer;
      height: 20px;
      width: 20px;
    }

    .slider-value {
      color: var(--color-text-muted);
      font-size: 13px;
      letter-spacing: 0.1px;
      min-width: 34px;
      text-align: right;
    }

    .color-picker-row {
      align-items: center;
      display: flex;
      gap: 4px;
    }

    .color-swatches {
      display: flex;
      flex: 1 1 auto;
      gap: 8px;
      min-width: 0;
      overflow-x: auto;
      padding: 4px 6px;
      scrollbar-width: none;
    }

    .color-swatches::-webkit-scrollbar {
      display: none;
    }

    .color-swatch {
      background: transparent;
      border: 1px solid rgba(0, 0, 0, 0.26);
      border-radius: 10px;
      cursor: pointer;
      flex: 0 0 auto;
      height: 56px;
      position: relative;
      width: 56px;
    }

    .color-swatch.selected {
      border: 2px solid #000000;
    }

    .color-check {
      display: none;
      inset: 0;
      place-items: center;
      position: absolute;
    }

    .color-check svg {
      height: 24px;
      width: 24px;
    }

    .color-swatch.selected .color-check {
      display: grid;
    }

    .switch-row {
      align-items: center;
      display: flex;
      gap: 5px;
      padding: 0 5px 0 5px;
    }

    .switch {
      cursor: pointer;
      display: inline-block;
      flex: 0 0 auto;
      height: 28px;
      position: relative;
      transform: scale(0.8);
      transform-origin: left center;
      width: 48px;
    }

    .switch-track {
      background: var(--color-switch-off);
      border-radius: 12px;
      inset: 2px;
      position: absolute;
      transition: background-color 120ms ease;
    }

    .switch-thumb {
      background: #fafafa;
      border-radius: 50%;
      box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
      height: 24px;
      left: 2px;
      position: absolute;
      top: 2px;
      transition: left 120ms ease, background-color 120ms ease;
      width: 24px;
    }

    .switch.active .switch-track {
      background: var(--color-switch-on);
    }

    .switch.active .switch-thumb {
      background: var(--color-primary);
      left: 22px;
    }

    .picker-opacity-disabled {
      opacity: 0.4;
    }

    .wheel-picker {
      background: linear-gradient(to bottom, rgba(255, 255, 255, 0.94), transparent 30%, transparent 70%, rgba(255, 255, 255, 0.94));
      height: var(--wheel-height);
      overflow-y: auto;
      position: relative;
      scroll-snap-type: y mandatory;
      scrollbar-width: none;
      width: 50px;
    }

    .wheel-picker::-webkit-scrollbar {
      display: none;
    }

    .wheel-picker.locked {
      pointer-events: none;
    }

    .wheel-picker.grey {
      background: #f5f5f5;
      border-radius: 8px;
    }

    .wheel-picker.grey::before {
      background: linear-gradient(to bottom, rgba(245, 245, 245, 0.96), transparent 30%, transparent 70%, rgba(245, 245, 245, 0.96));
      content: "";
      inset: 0;
      pointer-events: none;
      position: absolute;
      z-index: 1;
    }

    .wheel-item {
      align-items: center;
      color: var(--color-text);
      display: flex;
      font-size: 18px;
      font-weight: 600;
      height: var(--wheel-item-height);
      justify-content: center;
      scroll-snap-align: center;
    }

    .time-picker-row {
      align-items: center;
      display: flex;
      gap: 4px;
    }

    .time-colon {
      color: var(--color-text);
      font-size: 18px;
      font-weight: 700;
      letter-spacing: 0;
      text-align: center;
      width: 8px;
    }

    .time-uhr {
      color: var(--color-text-muted);
      font-size: 13px;
      letter-spacing: 0.1px;
      margin-left: 2px;
    }

    .manual-time-panel {
      background: #f5f5f5;
      border-radius: 12px;
      margin-top: 8px;
      padding: 16px;
    }

    .connection-status-row {
      align-items: center;
      display: flex;
      gap: 8px;
    }

    .connection-actions,
    .offline-actions {
      display: flex;
      gap: 8px;
      width: 100%;
    }

    .night-times-row {
      align-items: center;
      display: flex;
      flex-wrap: nowrap;
      gap: 0;
      justify-content: center;
      width: 100%;
    }

    .center-split-table {
      table-layout: fixed;
      width: 100%;
    }

    .night-time-block {
      align-items: center;
      display: flex;
      flex: 1 1 0;
      gap: 6px;
      justify-content: center;
    }

    .night-time-label {
      color: var(--color-text);
      display: inline-block;
      font-size: 13px;
      width: 30px;
    }

    .night-time-label-spacer {
      display: block;
      width: 4px;
    }

    .night-time-picker-row {
      gap: 0;
    }

    .night-time-picker-row .time-uhr {
      margin-left: 2px;
    }

    .night-time-picker-row .time-colon {
      width: 8px;
    }

    .timer-grid {
      display: flex;
      justify-content: space-evenly;
      margin-bottom: 16px;
      width: 100%;
    }

    .timer-cell,
    .offline-time-cell {
      text-align: center;
    }

    .offline-time-grid {
      align-items: center;
      display: flex;
      gap: 12px;
      justify-content: center;
      margin-bottom: 16px;
    }

    .alarm-layout {
      align-items: center;
      display: grid;
      grid-template-columns: 1fr 1fr;
      column-gap: 10px;
      margin-bottom: 10px;
      width: 100%;
    }

    .alarm-time-group {
      align-items: center;
      display: flex;
      flex: 0 0 auto;
      gap: 0;
    }

    .alarm-time-group .time-colon {
      width: 8px;
    }

    .alarm-time-group .time-uhr {
      margin-left: 3px;
    }

    .alarm-button-wrap {
      width: 150px;
    }

    .stack-label {
      font-size: 13px;
      letter-spacing: 0.1px;
      line-height: 1.25;
      text-align: center;
    }

    @media (max-width: 799px) {
      .appbar-slot {
        min-width: 50px;
      }

      .page {
        padding-top: calc(var(--appbar-height) + 12px);
      }

      .alarm-layout {
        column-gap: 10px;
      }

      .color-picker-row {
        gap: 0;
      }

      .color-nav {
        display: none;
      }

      .hide-on-narrow {
        display: none !important;
      }
    }

    @media (max-width: 520px) {
      .night-times-row {
        align-items: center;
        flex-direction: row;
        flex-wrap: nowrap;
        gap: 6px;
      }

      .night-time-block {
        gap: 4px;
      }

      .connection-status-row {
        align-items: stretch;
        flex-direction: column;
      }
      
      .connection-actions,
      .offline-actions {
        flex-direction: row;
        flex-wrap: nowrap;
      }

      .alarm-layout {
        column-gap: 8px;
      }

      .alarm-button-wrap {
        width: 150px;
      }

      .timer-grid {
        flex-wrap: wrap;
        gap: 16px 12px;
        justify-content: center;
      }

      .offline-time-grid {
        flex-wrap: wrap;
        gap: 12px;
      }
    }

    @media (max-width: 380px) {
      .page {
        padding-left: 8px;
        padding-right: 8px;
      }

      .card {
        padding: 12px;
      }

      .appbar {
        padding: 0 8px;
      }

      .appbar-title {
        font-size: 18px;
      }

      .nightTimePicker,
      .manual-time-panel {
        padding-left: 12px;
        padding-right: 12px;
      }
    }
  </style>
</head>
<body>
  <header class="appbar">
    <div class="appbar-slot">
      <button id="applyButton" class="appbar-button apply-button hidden" type="button" aria-label="Übernehmen">
        <svg viewBox="0 0 24 24" fill="none" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
          <polyline class="icon-stroke" points="20 6 9 17 4 12"></polyline>
        </svg>
        <span class="hide-on-narrow">Übernehmen</span>
      </button>
    </div>
    <div class="appbar-title">WORDCLOCK</div>
    <div class="appbar-slot trailing">
      <button id="powerButton" class="appbar-button power-on" type="button" aria-label="Ausschalten">
        <svg viewBox="0 0 24 24" fill="none" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path class="icon-stroke" d="M18.36 6.64a9 9 0 1 1-12.73 0"></path>
          <line class="icon-stroke" x1="12" y1="2" x2="12" y2="12"></line>
        </svg>
        <span id="powerButtonLabel" class="hide-on-narrow">Ausschalten</span>
      </button>
    </div>
  </header>

  <main class="page">
    <section class="cards" aria-label="WordClock Einstellungen">
      <article class="card" id="connectionCard">
        <div class="card-title">Verbindung</div>
        <div id="connectionConnected" class="hidden">
          <div class="connection-status-row">
            <span class="grow" style="font-size: 14px;">Verbunden mit: <span id="connectionSsid"></span></span>
            <button id="disconnectButton" class="btn-elevated" type="button" style="background: #607d8b; min-width: 88px; height: 36px;">Trennen</button>
          </div>
        </div>
        <div id="connectionDisconnected">
          <p class="info-text" style="margin-bottom: 12px;">Hinweis: Verbunden mit Access-Point der WordClock</p>
          <div class="divider" style="margin-bottom: 12px;"></div>
          <div class="text-field-wrap">
            <input id="ssidInput" class="text-field" type="text" placeholder=" ">
            <label class="text-field-label" for="ssidInput">SSID</label>
          </div>
          <div class="text-field-wrap">
            <input id="passwordInput" class="text-field" type="password" placeholder=" ">
            <label class="text-field-label" for="passwordInput">Passwort</label>
          </div>
          <div class="connection-actions" style="margin-top: 10px;">
            <button id="connectButton" class="btn-elevated grow" type="button" disabled>Verbinden</button>
            <button id="clearConnectionButton" class="btn-outline grow" type="button" disabled>Löschen</button>
          </div>
        </div>
      </article>

      <article class="card" id="visualCard">
        <div class="card-title">Darstellung</div>
        <div style="padding: 0 8px;">
          <div class="section-label">Helligkeit</div>
          <div style="height: 6px;"></div>
          <div class="slider-row">
            <input id="brightnessSlider" class="slider" type="range" min="0" max="100" value="70">
            <span id="brightnessValue" class="slider-value">70%</span>
          </div>
          <div style="height: 10px;"></div>
        </div>
        <div class="divider"></div>
        <div style="height: 8px;"></div>
        <div style="padding: 0 8px;">
          <div class="section-label">Farbstil</div>
          <div style="height: 8px;"></div>
          <div class="color-picker-row">
            <button id="colorPrevButton" class="color-nav" type="button" aria-label="Farben zurück">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
                <polyline points="15 18 9 12 15 6"></polyline>
              </svg>
            </button>
            <div id="colorPicker" class="color-swatches"></div>
            <button id="colorNextButton" class="color-nav" type="button" aria-label="Farben weiter">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
                <polyline points="9 18 15 12 9 6"></polyline>
              </svg>
            </button>
          </div>
        </div>
      </article>

      <article class="card" id="nightCard">
        <div class="card-title">Nachtmodus</div>
        <div class="switch-row" style="margin-bottom: 12px; padding-left: 5px; padding-right: 2px;">
          <div id="nightToggle" class="switch" role="switch" aria-checked="false" tabindex="0">
            <div class="switch-track"></div>
            <div class="switch-thumb"></div>
          </div>
          <span style="flex: 1; margin-left: 5px; font-size: 13px;">Automatisches Ein/Ausschalten</span>
        </div>
        <div id="nightTimePicker" class="picker-opacity-disabled" style="padding: 0 14px;">
          <table class="center-split-table" role="presentation">
            <colgroup>
              <col style="width: auto;">
              <col style="width: 40px;">
              <col style="width: auto;">
            </colgroup>
            <tbody>
              <tr>
                <td style="vertical-align: middle; text-align: center;">
                  <div class="night-time-block" style="justify-content: center;">
                    <span class="night-time-label">Ein:</span>
                    <div class="night-time-label-spacer" aria-hidden="true"></div>
                    <div class="time-picker-row night-time-picker-row">
                      <div id="nightOnHour" class="wheel-picker" style="width: 35px;"></div>
                      <span class="time-colon">:</span>
                      <div id="nightOnMin" class="wheel-picker" style="width: 35px;"></div>
                      <span class="time-uhr">Uhr</span>
                    </div>
                  </div>
                </td>
                <td style="vertical-align: middle;"></td>
                <td style="vertical-align: middle; text-align: center;">
                  <div class="night-time-block" style="justify-content: center;">
                    <span class="night-time-label">Aus:</span>
                    <div class="night-time-label-spacer" aria-hidden="true"></div>
                    <div class="time-picker-row night-time-picker-row">
                      <div id="nightOffHour" class="wheel-picker" style="width: 35px;"></div>
                      <span class="time-colon">:</span>
                      <div id="nightOffMin" class="wheel-picker" style="width: 35px;"></div>
                      <span class="time-uhr">Uhr</span>
                    </div>
                  </div>
                </td>
              </tr>
            </tbody>
          </table>
        </div>
      </article>

      <article class="card" id="alarmCard">
        <div class="card-title">Wecker</div>
        <table class="center-split-table" role="presentation" style="margin-bottom: 10px;">
          <colgroup>
            <col style="width: auto;">
            <col style="width: 40px;">
            <col style="width: auto;">
          </colgroup>
          <tbody>
            <tr>
              <td style="vertical-align: middle; text-align: center;">
                <div class="alarm-time-group" style="justify-content: center;">
                  <div id="alarmHour" class="wheel-picker" style="width: 35px;"></div>
                  <span class="time-colon">:</span>
                  <div id="alarmMin" class="wheel-picker" style="width: 35px;"></div>
                  <span class="time-uhr">Uhr</span>
                </div>
              </td>
              <td style="vertical-align: middle;"></td>
              <td style="vertical-align: middle; text-align: center;">
                <div class="alarm-button-wrap">
                  <button id="alarmButton" class="btn-elevated" type="button" style="min-width: 150px; width: 100%;">Aktivieren</button>
                </div>
              </td>
            </tr>
          </tbody>
        </table>
      </article>

      <article class="card" id="timerCard">
        <div class="card-title">Timer</div>
        <div class="timer-grid">
          <div class="timer-cell">
            <div class="label-small" style="margin-bottom: 6px;">Stunden</div>
            <div id="timerHour" class="wheel-picker" style="width: 70px;"></div>
          </div>
          <div class="timer-cell">
            <div class="label-small" style="margin-bottom: 6px;">Minuten</div>
            <div id="timerMin" class="wheel-picker" style="width: 70px;"></div>
          </div>
          <div class="timer-cell">
            <div class="label-small" style="margin-bottom: 6px;">Sekunden</div>
            <div id="timerSec" class="wheel-picker" style="width: 70px;"></div>
          </div>
        </div>
        <button id="timerButton" class="btn-elevated" type="button" style="width: 100%;">Starten</button>
      </article>

      <article class="card" id="offlineCard">
        <div class="card-title">Offline-Modus</div>
        <div class="switch-row" style="margin-bottom: 16px; align-items: flex-start;">
          <div id="offlineToggle" class="switch" role="switch" aria-checked="false" tabindex="0">
            <div class="switch-track"></div>
            <div class="switch-thumb"></div>
          </div>
          <span style="flex: 1; margin-left: 5px; font-size: 14px;">WordClock offline betreiben</span>
        </div>

        <div class="offline-actions" style="margin-bottom: 16px; gap: 10px;">
          <button id="manualTimeButton" class="btn-outline grow" type="button" style="height: 44px; border-radius: 10px;" disabled>
            <span class="stack-label">Manuelle<br>Eingabe</span>
          </button>
          <button id="systemTimeButton" class="btn-elevated grow" type="button" style="height: 44px; border-radius: 10px;" disabled>
            <span class="stack-label">Systemzeit<br>verwenden</span>
          </button>
        </div>
        <div id="manualTimePanel" class="manual-time-panel hidden">
          <div class="offline-time-grid">
            <div class="offline-time-cell">
              <div class="label-small" style="margin-bottom: 8px;">Std</div>
              <div id="offlineHour" class="wheel-picker grey" style="width: 70px;"></div>
            </div>
            <div class="offline-time-cell">
              <div class="label-small" style="margin-bottom: 8px;">Min</div>
              <div id="offlineMin" class="wheel-picker grey" style="width: 70px;"></div>
            </div>
            <div class="offline-time-cell">
              <div class="label-small" style="margin-bottom: 8px;">Sek</div>
              <div id="offlineSec" class="wheel-picker grey" style="width: 70px;"></div>
            </div>
          </div>
          <button id="applyOfflineTimeButton" class="btn-elevated" type="button" style="width: 100%; height: 44px; border-radius: 10px;">Übernehmen</button>
        </div>
      </article>
    </section>
  </main>

  <script>
        // --- Triple-Click-Reset auf Titel ---
        document.addEventListener('DOMContentLoaded', function() {
          const title = document.querySelector('.appbar-title');
          let lastClick = 0;
          let clickCount = 0;
          title.addEventListener('click', async function() {
            const now = Date.now();
            if (now - lastClick < 600) {
              clickCount++;
            } else {
              clickCount = 1;
            }
            lastClick = now;
            if (clickCount === 3) {
              clickCount = 0;
              if (confirm('WordClock wirklich auf Werkseinstellungen zurücksetzen?')) {
                try {
                  await fetch('/api/parameters', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/x-www-form-urlencoded; charset=utf-8' },
                    body: 'resetConfig=1'
                  });
                  setTimeout(() => location.reload(), 1200);
                } catch (e) {
                  alert('Reset fehlgeschlagen: ' + e);
                }
              }
            }
          });
        });
    const state = {
      powerOn: 1,
      isConnected: 0,
      loginSaved: 0,
      ssid: '',
      password: '',
      brightness: 70,
      colorRed: 36,
      colorGreen: 36,
      colorBlue: 36,
      enableNightMode: 0,
      displayOnStunden: 0,
      displayOnMinuten: 0,
      displayOffStunden: 0,
      displayOffMinuten: 0,
      alarmEnable: 0,
      alarmTimeStunden: 0,
      alarmTimeMinuten: 0,
      timerEnable: 0,
      timerDurationStunden: 0,
      timerDurationMinuten: 0,
      timerDurationSekunden: 0,
      timerAusloesungStunden: 0,
      timerAusloesungMinuten: 0,
      timerAusloesungSekunden: 0,
      offlineMode: 0,
      aktstunde: 0,
      aktminute: 0,
      aktsekunde: 0,
      utcx: 1,
      hasChanges: false
    };

    let baseline = { ...state };
    const alarmUi = {
      selectedHours: 7,
      selectedMinutes: 0,
      isFinished: false
    };
    const apiBase = '';
    let timerInterval = null;
    let alarmInterval = null;
    let timerCountdownState = { hours: 0, minutes: 0, seconds: 0 }; // Lokaler Countdown-State, der nicht die ESP-state beeinflusst
    const wheels = {};

    const colors = [
      { r: 255, g: 243, b: 224 },
      { r: 255, g: 255, b: 255 },
      { r: 230, g: 190, b: 40 },
      { r: 200, g: 110, b: 35 },
      { r: 180, g: 40, b: 40 },
      { r: 180, g: 70, b: 120 },
      { r: 110, g: 70, b: 180 },
      { r: 60, g: 110, b: 180 },
      { r: 50, g: 150, b: 150 },
      { r: 50, g: 150, b: 80 }
    ];

    function isWideLayout() {
      return window.innerWidth >= 800;
    }

    function clamp(value, min, max) {
      return Math.min(max, Math.max(min, value));
    }

    function intFrom(value, fallback) {
      const parsed = Number.parseInt(value, 10);
      return Number.isNaN(parsed) ? fallback : parsed;
    }

    async function fetchParameters() {
      const response = await fetch(`${apiBase}/api/parameters`);
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      return response.json();
    }

    async function postParameters(payload) {
      const params = new URLSearchParams();
      Object.entries(payload).forEach(([key, value]) => {
        params.set(key, String(value));
      });
      const response = await fetch(`${apiBase}/api/parameters`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded; charset=utf-8' },
        body: params.toString()
      });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      return true;
    }

    async function sendParameters() {
      // Alarm- und Timer-Felder werden hier bewusst NICHT gesendet.
      // Diese werden ausschliesslich ueber sendAlarmParameters() bzw.
      // sendTimerParameters() uebertragen, um Cross-Domain-Konflikte im
      // Backend zu vermeiden.
      return postParameters({
        powerOn: state.powerOn,
        isConnected: state.isConnected,
        loginSaved: state.loginSaved,
        ssid: state.ssid,
        password: state.password,
        brightness: state.brightness,
        RGBValueRed: state.colorRed,
        RGBValueGreen: state.colorGreen,
        RGBValueBlue: state.colorBlue,
        EnableNightMode: state.enableNightMode,
        displayOnStunden: state.displayOnStunden,
        displayOnMinuten: state.displayOnMinuten,
        displayOffStunden: state.displayOffStunden,
        displayOffMinuten: state.displayOffMinuten,
        offlineMode: state.offlineMode,
        sendTimeMillis: Date.now()
      });
    }

    async function sendAlarmParameters() {
      return postParameters({
        intentDomain: 'alarm',
        alarmEnable: state.alarmEnable,
        alarmTimeStunden: state.alarmTimeStunden,
        alarmTimeMinuten: state.alarmTimeMinuten,
        sendTimeMillis: Date.now()
      });
    }

    async function sendTimerParameters() {
      return postParameters({
        intentDomain: 'timer',
        timerEnable: state.timerEnable,
        timerDurationStunden: state.timerDurationStunden,
        timerDurationMinuten: state.timerDurationMinuten,
        timerDurationSekunden: state.timerDurationSekunden,
        timerAusloesungStunden: state.timerAusloesungStunden,
        timerAusloesungMinuten: state.timerAusloesungMinuten,
        timerAusloesungSekunden: state.timerAusloesungSekunden,
        sendTimeMillis: Date.now()
      });
    }

    async function sendOfflineTimeParameters() {
      // Sende die lokale Zeit direkt (API konvertiert zu UTC intern)
      return postParameters({
        offlineMode: state.offlineMode,
        aktstunde: state.aktstunde,
        aktminute: state.aktminute,
        aktsekunde: state.aktsekunde,
        sendTimeMillis: Date.now()
      });
    }

    function computeNewChanges() {
      if (state.offlineMode !== baseline.offlineMode) return true;
      if (state.offlineMode === 0) {
        if (state.ssid !== baseline.ssid) return true;
        if (state.password !== baseline.password) return true;
      }
      if (Math.abs(state.brightness - baseline.brightness) > 0.01) return true;
      if (state.colorRed !== baseline.colorRed) return true;
      if (state.colorGreen !== baseline.colorGreen) return true;
      if (state.colorBlue !== baseline.colorBlue) return true;
      if (state.enableNightMode !== baseline.enableNightMode) return true;
      if (state.enableNightMode === 1) {
        if (state.displayOffStunden !== baseline.displayOffStunden) return true;
        if (state.displayOffMinuten !== baseline.displayOffMinuten) return true;
        if (state.displayOnStunden !== baseline.displayOnStunden) return true;
        if (state.displayOnMinuten !== baseline.displayOnMinuten) return true;
      }
      return false;
    }

    function syncApplyButton() {
      state.hasChanges = computeNewChanges();
      document.getElementById('applyButton').classList.toggle('hidden', !state.hasChanges);
    }

    function setBaselineFromState() {
      baseline = { ...state };
      syncApplyButton();
    }

    function updatePowerButtonUI() {
      const button = document.getElementById('powerButton');
      const label = document.getElementById('powerButtonLabel');
      const isOn = state.powerOn === 1;
      button.classList.toggle('power-on', isOn);
      button.classList.toggle('power-off', !isOn);
      button.setAttribute('aria-label', isOn ? 'Ausschalten' : 'Einschalten');
      label.textContent = isOn ? 'Ausschalten' : 'Einschalten';
      ['connectionCard', 'visualCard', 'nightCard', 'alarmCard', 'timerCard', 'offlineCard'].forEach((id) => {
        document.getElementById(id).classList.toggle('disabled', !isOn);
      });
    }

    function updateConnectionButtons() {
      const ssid = document.getElementById('ssidInput').value.trim();
      const password = document.getElementById('passwordInput').value;
      const ssidLower = ssid.toLowerCase();
      const noPasswordSsid = ssidLower === 'esp' || ssidLower === 'esp-access-point';
      const canConnect = ssid.length > 0 && (noPasswordSsid || password.length > 0);
      document.getElementById('connectButton').disabled = !canConnect;
      document.getElementById('clearConnectionButton').disabled = !(ssid.length > 0 || password.length > 0);
    }

    function updateConnectionUI() {
      const connected = state.loginSaved === 1 && state.ssid.length > 0;
      document.getElementById('connectionConnected').classList.toggle('hidden', !connected);
      document.getElementById('connectionDisconnected').classList.toggle('hidden', connected);
      document.getElementById('connectionSsid').textContent = state.ssid;
      document.getElementById('ssidInput').value = state.ssid;
      document.getElementById('passwordInput').value = state.password;
      updateConnectionButtons();
    }

    function updateSliderUI() {
      const slider = document.getElementById('brightnessSlider');
      slider.value = String(state.brightness);
      slider.style.setProperty('--slider-progress', `${state.brightness}%`);
      document.getElementById('brightnessValue').textContent = `${Math.round(state.brightness)}%`;
    }

    function initColorPicker() {
      const picker = document.getElementById('colorPicker');
      picker.innerHTML = '';
      // Anzahl der Wiederholungen für "endloses" Scrollen
      const repeatFactor = 30;
      for (let i = 0; i < repeatFactor; i++) {
        colors.forEach((color, colorIdx) => {
          const button = document.createElement('button');
          button.type = 'button';
          button.className = 'color-swatch';
          button.setAttribute('aria-label', `Farbe ${color.r}, ${color.g}, ${color.b}`);
          button.setAttribute('aria-pressed', 'false');
          button.style.backgroundColor = `rgb(${color.r}, ${color.g}, ${color.b})`;
          button.dataset.colorIdx = colorIdx;
          const check = document.createElement('span');
          check.className = 'color-check';
          const luminance = (0.299 * color.r + 0.587 * color.g + 0.114 * color.b) / 255;
          const strokeColor = luminance > 0.6 ? '#000000' : '#ffffff';
          check.innerHTML = `<svg viewBox="0 0 24 24" fill="none" stroke="${strokeColor}" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><polyline points="20 6 9 17 4 12"></polyline></svg>`;
          button.appendChild(check);
          button.addEventListener('click', () => {
            state.colorRed = color.r;
            state.colorGreen = color.g;
            state.colorBlue = color.b;
            updateColorSelection();
            syncApplyButton();
          });
          picker.appendChild(button);
        });
      }
      // Setze Scrollposition in die Mitte
      setTimeout(() => {
        picker.scrollLeft = picker.scrollWidth / 2 - picker.clientWidth / 2;
      }, 0);
      // Event für "endloses" Scrollen
      picker.addEventListener('scroll', () => {
        const maxScroll = picker.scrollWidth - picker.clientWidth;
        // Wenn fast am Anfang oder Ende, springe wieder in die Mitte
        if (picker.scrollLeft < 32) {
          picker.scrollLeft = picker.scrollWidth / 2 - picker.clientWidth / 2;
        } else if (picker.scrollLeft > maxScroll - 32) {
          picker.scrollLeft = picker.scrollWidth / 2 - picker.clientWidth / 2;
        }
      });
      updateColorSelection();
    }

    function updateColorSelection() {
      // Da die Swatches mehrfach gerendert werden, markiere alle passenden
      document.querySelectorAll('.color-swatch').forEach((node) => {
        const colorIdx = Number(node.dataset.colorIdx);
        const color = colors[colorIdx];
        const selected = color.r === state.colorRed && color.g === state.colorGreen && color.b === state.colorBlue;
        node.classList.toggle('selected', selected);
        node.setAttribute('aria-pressed', selected ? 'true' : 'false');
      });
    }

    function setSwitchState(id, enabled) {
      const toggle = document.getElementById(id);
      toggle.classList.toggle('active', enabled);
      toggle.setAttribute('aria-checked', enabled ? 'true' : 'false');
    }

    function setWheelLocked(id, locked) {
      document.getElementById(id).classList.toggle('locked', locked);
    }

    function promptWheelValue(label, min, max, currentValue) {
      const raw = window.prompt(`${label} (${min}-${max})`, String(currentValue).padStart(2, '0'));
      if (raw === null) return null;
      const parsed = Number.parseInt(raw.trim(), 10);
      if (Number.isNaN(parsed) || parsed < min || parsed > max) {
        alert(`Bitte eine Zahl zwischen ${min} und ${max} eingeben.`);
        return null;
      }
      return parsed;
    }

    function openWheelInputFlow(sequence, startIndex) {
      for (let i = startIndex; i < sequence.length; i += 1) {
        const step = sequence[i];
        const current = step.wheel.getValue();
        const next = promptWheelValue(step.label, step.min, step.max, current);
        if (next === null) return;
        step.wheel.setValue(next);
        if (typeof step.onCommit === 'function') step.onCommit(next);
      }
    }

    function updateNightModeUI() {
      const enabled = state.enableNightMode === 1;
      setSwitchState('nightToggle', enabled);
      document.getElementById('nightTimePicker').classList.toggle('picker-opacity-disabled', !enabled);
      ['nightOnHour', 'nightOnMin', 'nightOffHour', 'nightOffMin'].forEach((id) => setWheelLocked(id, !enabled));
    }

    function updateOfflineModeUI() {
      const enabled = state.offlineMode === 1;
      setSwitchState('offlineToggle', enabled);
      document.getElementById('manualTimeButton').disabled = !enabled;
      document.getElementById('systemTimeButton').disabled = !enabled;
      if (!enabled) document.getElementById('manualTimePanel').classList.add('hidden');

      // AP-Modus: Switch deaktivieren, aber kein Hinweis mehr anzeigen
      const isApMode = state.isConnected === 0;
      const offlineToggle = document.getElementById('offlineToggle');
      if (isApMode) {
        offlineToggle.classList.add('disabled');
        offlineToggle.setAttribute('tabindex', '-1');
      } else {
        offlineToggle.classList.remove('disabled');
        offlineToggle.setAttribute('tabindex', '0');
      }
    }

    function updateAlarmButtonUI(mode) {
      const button = document.getElementById('alarmButton');
      if (mode === 'running') {
        button.textContent = 'Deaktivieren';
        button.className = 'btn-neutral';
      } else if (mode === 'finished') {
        button.textContent = 'Zurücksetzen';
        button.className = 'btn-success-outline';
      } else {
        button.textContent = 'Aktivieren';
        button.className = 'btn-elevated';
      }
    }

    function updateTimerButtonUI(mode) {
      const button = document.getElementById('timerButton');
      if (mode === 'running') {
        button.textContent = 'Abbrechen';
        button.className = 'btn-neutral';
      } else if (mode === 'finished') {
        button.textContent = 'Zurücksetzen';
        button.className = 'btn-success-outline';
      } else {
        button.textContent = 'Starten';
        button.className = 'btn-elevated';
      }
    }

    function createWheelPicker(element, max, initialValue, onValueCommitted, inputLabel = 'Wert', onDoubleClick = null) {
      const itemHeight = 56;
      element.innerHTML = '';
      element.title = 'Doppelklick: Wert per Tastatur eingeben';
      for (let index = 0; index <= max; index += 1) {
        const item = document.createElement('div');
        item.className = 'wheel-item';
        item.textContent = String(index).padStart(2, '0');
        element.appendChild(item);
      }
      let currentValue = clamp(initialValue, 0, max);
      element.scrollTop = currentValue * itemHeight;
      let timeoutId = null;
      element.addEventListener('scroll', () => {
        window.clearTimeout(timeoutId);
        timeoutId = window.setTimeout(() => {
          currentValue = clamp(Math.round(element.scrollTop / itemHeight), 0, max);
          element.scrollTop = currentValue * itemHeight;
          onValueCommitted(currentValue);
        }, 100);
      });
      element.addEventListener('dblclick', () => {
        if (element.classList.contains('locked')) return;
        if (typeof onDoubleClick === 'function') {
          onDoubleClick();
          return;
        }
        const startValue = clamp(Math.round(element.scrollTop / itemHeight), 0, max);
        const nextValue = promptWheelValue(inputLabel, 0, max, startValue);
        if (nextValue === null) return;
        currentValue = nextValue;
        element.scrollTop = currentValue * itemHeight;
        onValueCommitted(currentValue);
      });
      return {
        getValue() {
          // Stets live aus scrollTop lesen, damit kein veralteter currentValue
          // zurueckgegeben wird, wenn der Button vor Ablauf des 100ms-Debounce
          // geklickt wird.
          return clamp(Math.round(element.scrollTop / itemHeight), 0, max);
        },
        setValue(value) {
          currentValue = clamp(value, 0, max);
          element.scrollTop = currentValue * itemHeight;
        }
      };
    }

    function stopAlarmWatcher() {
      if (alarmInterval) {
        window.clearInterval(alarmInterval);
        alarmInterval = null;
      }
    }

    function startAlarmWatcher() {
      stopAlarmWatcher();
      alarmInterval = window.setInterval(() => {
        const now = new Date();
        if (state.alarmEnable === 1 && now.getHours() === alarmUi.selectedHours && now.getMinutes() === alarmUi.selectedMinutes) {
          // Nur UI-Status aendern, die ESP-Parameter werden nicht lokal ueberschrieben.
          alarmUi.isFinished = true;
          stopAlarmWatcher();
          updateAlarmButtonUI('finished');
          setWheelLocked('alarmHour', false);
          setWheelLocked('alarmMin', false);
        }
      }, 1000);
    }

    function stopTimerCountdown() {
      if (timerInterval) {
        window.clearInterval(timerInterval);
        timerInterval = null;
      }
    }

    function setTimerWheelValues(hours, minutes, seconds) {
      wheels.timerHour.setValue(hours);
      wheels.timerMin.setValue(minutes);
      wheels.timerSec.setValue(seconds);
    }

    function computeRemainingTimerState() {
      // Wenn der Timer läuft, verwende den lokalen Countdown-State statt die original state
      if (timerInterval !== null) {
        return timerCountdownState;
      }
      
      let initialHours = state.timerDurationStunden;
      let initialMinutes = state.timerDurationMinuten;
      let initialSeconds = state.timerDurationSekunden;
      if (state.timerEnable === 1 && (state.timerAusloesungStunden !== 0 || state.timerAusloesungMinuten !== 0 || state.timerAusloesungSekunden !== 0)) {
        const now = new Date();
        const startSeconds = state.timerAusloesungStunden * 3600 + state.timerAusloesungMinuten * 60 + state.timerAusloesungSekunden;
        const durationSeconds = state.timerDurationStunden * 3600 + state.timerDurationMinuten * 60 + state.timerDurationSekunden;
        const triggerSeconds = (startSeconds + durationSeconds) % (24 * 3600);
        const nowSeconds = now.getHours() * 3600 + now.getMinutes() * 60 + now.getSeconds();
        let expired = false;
        if (startSeconds <= triggerSeconds) {
          expired = nowSeconds >= triggerSeconds || nowSeconds < startSeconds;
        } else {
          expired = nowSeconds >= triggerSeconds && nowSeconds < startSeconds;
        }
        if (expired) {
          initialHours = 0;
          initialMinutes = 0;
          initialSeconds = 0;
        } else {
          let remaining = triggerSeconds - nowSeconds;
          if (remaining < 0) remaining += 24 * 3600;
          initialHours = Math.floor(remaining / 3600);
          initialMinutes = Math.floor((remaining % 3600) / 60);
          initialSeconds = remaining % 60;
        }
      }
      return { hours: initialHours, minutes: initialMinutes, seconds: initialSeconds };
    }

    function startTimerCountdown() {
      stopTimerCountdown();
      // Initialisiere den lokalen Countdown-State mit der aktuellen Duration
      let totalSeconds = state.timerDurationStunden * 3600 + state.timerDurationMinuten * 60 + state.timerDurationSekunden;
      timerCountdownState = { 
        hours: state.timerDurationStunden, 
        minutes: state.timerDurationMinuten, 
        seconds: state.timerDurationSekunden 
      };
      
      timerInterval = window.setInterval(() => {
        // Berechne die verbleibende Zeit basierend auf dem lokalen Countdown-State
        let totalSeconds = timerCountdownState.hours * 3600 + timerCountdownState.minutes * 60 + timerCountdownState.seconds;
        
        if (totalSeconds <= 0) {
          stopTimerCountdown();
          // Timer ist abgelaufen: Nur lokales UI aktualisieren
          // NICHT timerEnable=0 senden - sonst triggert automatischer Reset auf dem ESP
          // Der Nutzer soll den Timer manuell über den "Zurücksetzen"-Button resetten
          timerCountdownState = { hours: 0, minutes: 0, seconds: 0 };
          setTimerWheelValues(0, 0, 0);
          updateTimerButtonUI('finished');
          setWheelLocked('timerHour', false);
          setWheelLocked('timerMin', false);
          setWheelLocked('timerSec', false);
          // WICHTIG: Hier NICHT sendTimerParameters() aufrufen!
          // Das würde timerEnable=0 senden und den automatischen Reset triggern
          return;
        }
        
        totalSeconds -= 1;
        timerCountdownState.hours = Math.floor(totalSeconds / 3600);
        timerCountdownState.minutes = Math.floor((totalSeconds % 3600) / 60);
        timerCountdownState.seconds = totalSeconds % 60;
        setTimerWheelValues(timerCountdownState.hours, timerCountdownState.minutes, timerCountdownState.seconds);
      }, 1000);
    }

    function refreshAlarmUI() {
      if (state.alarmEnable === 1) {
        alarmUi.selectedHours = state.alarmTimeStunden;
        alarmUi.selectedMinutes = state.alarmTimeMinuten;
        alarmUi.isFinished = false;
        wheels.alarmHour.setValue(alarmUi.selectedHours);
        wheels.alarmMin.setValue(alarmUi.selectedMinutes);
        updateAlarmButtonUI('running');
        setWheelLocked('alarmHour', true);
        setWheelLocked('alarmMin', true);
        startAlarmWatcher();
      } else if (alarmUi.isFinished) {
        wheels.alarmHour.setValue(alarmUi.selectedHours);
        wheels.alarmMin.setValue(alarmUi.selectedMinutes);
        updateAlarmButtonUI('finished');
        setWheelLocked('alarmHour', false);
        setWheelLocked('alarmMin', false);
        stopAlarmWatcher();
      } else {
        wheels.alarmHour.setValue(alarmUi.selectedHours);
        wheels.alarmMin.setValue(alarmUi.selectedMinutes);
        updateAlarmButtonUI('idle');
        setWheelLocked('alarmHour', false);
        setWheelLocked('alarmMin', false);
        stopAlarmWatcher();
      }
    }

    function refreshTimerUI() {
      const remaining = computeRemainingTimerState();
      setTimerWheelValues(remaining.hours, remaining.minutes, remaining.seconds);
      // WICHTIG: Nicht die state-Dauer mutieren! Das würde zu Konflikten mit dem Wecker führen.
      // Die state für timerDuration bleibt bei der ursprünglichen Dauer des Benutzers.
      if (state.timerEnable === 1 && (remaining.hours + remaining.minutes + remaining.seconds) > 0) {
        updateTimerButtonUI('running');
        setWheelLocked('timerHour', true);
        setWheelLocked('timerMin', true);
        setWheelLocked('timerSec', true);
        startTimerCountdown();
      } else {
        stopTimerCountdown();
        updateTimerButtonUI('idle');
        setWheelLocked('timerHour', false);
        setWheelLocked('timerMin', false);
        setWheelLocked('timerSec', false);
      }
    }

    function applyLayoutMode() {
      document.getElementById('applyButton').classList.toggle('icon-only', !isWideLayout());
      document.getElementById('powerButton').classList.toggle('icon-only', !isWideLayout());
    }

    async function saveAndRefreshBaseline() {
      await sendParameters();
      setBaselineFromState();
      updateConnectionUI();
    }

    function setupEventListeners() {
      window.addEventListener('resize', applyLayoutMode);

      document.getElementById('powerButton').addEventListener('click', async () => {
        state.powerOn = state.powerOn === 1 ? 0 : 1;
        updatePowerButtonUI();
        try {
          await sendParameters();
        } catch (error) {
          console.error(error);
        }
      });

      document.getElementById('applyButton').addEventListener('click', async () => {
        const enteredSsid = document.getElementById('ssidInput').value.trim();
        const enteredPassword = document.getElementById('passwordInput').value;
        if (enteredSsid.length > 0 && enteredSsid.toLowerCase() !== 'esp') {
          state.offlineMode = 0;
          state.ssid = enteredSsid;
          state.password = enteredPassword;
        } else if (state.offlineMode === 1) {
          state.ssid = '';
          state.password = '';
        } else {
          state.ssid = enteredSsid;
          state.password = enteredPassword;
        }
        try {
          await saveAndRefreshBaseline();
        } catch (error) {
          alert(`Fehler beim Speichern: ${error.message}`);
        }
      });

      document.getElementById('ssidInput').addEventListener('input', () => {
        state.ssid = document.getElementById('ssidInput').value.trim();
        updateConnectionButtons();
        syncApplyButton();
      });

      document.getElementById('passwordInput').addEventListener('input', () => {
        state.password = document.getElementById('passwordInput').value;
        updateConnectionButtons();
        syncApplyButton();
      });

      document.getElementById('connectButton').addEventListener('click', async () => {
        state.ssid = document.getElementById('ssidInput').value.trim();
        state.password = document.getElementById('passwordInput').value;
        state.loginSaved = 1;
        state.isConnected = 1;
        if (state.ssid.length > 0 && state.ssid.toLowerCase() !== 'esp') state.offlineMode = 0;
        try {
          await sendParameters();
          setBaselineFromState();
          updateConnectionUI();
          alert('Verbinden Sie sich mit dem eingegebenen WLAN und laden Sie diese Seite neu.');
        } catch (error) {
          updateConnectionUI();
          console.error(error);
        }
      });

      document.getElementById('disconnectButton').addEventListener('click', async () => {
        state.loginSaved = 0;
        state.isConnected = 0;
        state.ssid = '';
        state.password = '';
        try {
          await sendParameters();
          setBaselineFromState();
          updateConnectionUI();
          alert('Die WordClock startet den Access Point. Verbinden Sie sich mit "WordClock".');
        } catch (error) {
          updateConnectionUI();
          console.error(error);
        }
      });

      document.getElementById('clearConnectionButton').addEventListener('click', () => {
        document.getElementById('ssidInput').value = '';
        document.getElementById('passwordInput').value = '';
        state.ssid = '';
        state.password = '';
        updateConnectionButtons();
        syncApplyButton();
      });

      const brightnessSlider = document.getElementById('brightnessSlider');
      brightnessSlider.addEventListener('input', () => {
        state.brightness = intFrom(brightnessSlider.value, 70);
        updateSliderUI();
        syncApplyButton();
      });

      document.getElementById('colorPrevButton').addEventListener('click', () => {
        document.getElementById('colorPicker').scrollBy({ left: -64, behavior: 'smooth' });
      });

      document.getElementById('colorNextButton').addEventListener('click', () => {
        document.getElementById('colorPicker').scrollBy({ left: 64, behavior: 'smooth' });
      });

      document.getElementById('nightToggle').addEventListener('click', () => {
        state.enableNightMode = state.enableNightMode === 1 ? 0 : 1;
        updateNightModeUI();
        syncApplyButton();
      });

      document.getElementById('nightToggle').addEventListener('keydown', (event) => {
        if (event.key === 'Enter' || event.key === ' ') {
          event.preventDefault();
          document.getElementById('nightToggle').click();
        }
      });

      document.getElementById('alarmButton').addEventListener('click', async () => {
        const text = document.getElementById('alarmButton').textContent;
        if (text === 'Zurücksetzen') {
          alarmUi.isFinished = false;
          state.alarmEnable = 0;
          state.alarmTimeStunden = 0;
          state.alarmTimeMinuten = 0;
          refreshAlarmUI();
          try {
            await sendAlarmParameters();
          } catch (error) {
            console.error(error);
          }
          return;
        }
        if (state.alarmEnable === 1) {
          state.alarmEnable = 0;
          alarmUi.isFinished = false;
          refreshAlarmUI();
          try {
            await sendAlarmParameters();
          } catch (error) {
            console.error(error);
          }
          return;
        }
        alarmUi.selectedHours = wheels.alarmHour.getValue();
        alarmUi.selectedMinutes = wheels.alarmMin.getValue();
        alarmUi.isFinished = false;
        state.alarmTimeStunden = alarmUi.selectedHours;
        state.alarmTimeMinuten = alarmUi.selectedMinutes;
        state.alarmEnable = 1;
        refreshAlarmUI();
        try {
          await sendAlarmParameters();
        } catch (error) {
          console.error(error);
        }
      });

      document.getElementById('timerButton').addEventListener('click', async () => {
        const buttonText = document.getElementById('timerButton').textContent;
        if (buttonText === 'Zurücksetzen' || state.timerEnable === 1) {
          stopTimerCountdown();
          state.timerEnable = 0;
          state.timerDurationStunden = 0;
          state.timerDurationMinuten = 0;
          state.timerDurationSekunden = 0;
          state.timerAusloesungStunden = 0;
          state.timerAusloesungMinuten = 0;
          state.timerAusloesungSekunden = 0;
          setTimerWheelValues(0, 0, 0);
          updateTimerButtonUI('idle');
          setWheelLocked('timerHour', false);
          setWheelLocked('timerMin', false);
          setWheelLocked('timerSec', false);
          try {
            await sendTimerParameters();
          } catch (error) {
            console.error(error);
          }
          return;
        }

        const hours = wheels.timerHour.getValue();
        const minutes = wheels.timerMin.getValue();
        const seconds = wheels.timerSec.getValue();
        const totalSeconds = hours * 3600 + minutes * 60 + seconds;
        if (totalSeconds <= 0) return;

        const now = new Date();
        state.timerEnable = 1;
        state.timerDurationStunden = hours;
        state.timerDurationMinuten = minutes;
        state.timerDurationSekunden = seconds;
        state.timerAusloesungStunden = now.getHours();
        state.timerAusloesungMinuten = now.getMinutes();
        state.timerAusloesungSekunden = now.getSeconds();
        updateTimerButtonUI('running');
        setWheelLocked('timerHour', true);
        setWheelLocked('timerMin', true);
        setWheelLocked('timerSec', true);
        startTimerCountdown();
        try {
          await sendTimerParameters();
        } catch (error) {
          console.error(error);
        }
      });

      document.getElementById('offlineToggle').addEventListener('click', () => {
        if (state.isConnected === 0) return; // Im AP-Modus nicht bedienbar
        state.offlineMode = state.offlineMode === 1 ? 0 : 1;
        if (state.offlineMode === 1) {
          state.ssid = '';
          state.password = '';
          document.getElementById('ssidInput').value = '';
          document.getElementById('passwordInput').value = '';
        }
        updateOfflineModeUI();
        updateConnectionButtons();
        syncApplyButton();
      });

      document.getElementById('offlineToggle').addEventListener('keydown', (event) => {
        if (event.key === 'Enter' || event.key === ' ') {
          event.preventDefault();
          document.getElementById('offlineToggle').click();
        }
      });

      document.getElementById('manualTimeButton').addEventListener('click', () => {
        document.getElementById('manualTimePanel').classList.toggle('hidden');
      });

      document.getElementById('systemTimeButton').addEventListener('click', async () => {
        const now = new Date();
        state.aktstunde = now.getHours();
        state.aktminute = now.getMinutes();
        state.aktsekunde = now.getSeconds();
        wheels.offlineHour.setValue(state.aktstunde);
        wheels.offlineMin.setValue(state.aktminute);
        wheels.offlineSec.setValue(state.aktsekunde);
        try {
          await sendOfflineTimeParameters();
          baseline.aktstunde = state.aktstunde;
          baseline.aktminute = state.aktminute;
          baseline.aktsekunde = state.aktsekunde;
          baseline.offlineMode = state.offlineMode;
          syncApplyButton();
          alert('Systemzeit wurde übernommen');
        } catch (error) {
          alert(`Fehler: ${error.message}`);
        }
      });

      document.getElementById('applyOfflineTimeButton').addEventListener('click', async () => {
        state.aktstunde = wheels.offlineHour.getValue();
        state.aktminute = wheels.offlineMin.getValue();
        state.aktsekunde = wheels.offlineSec.getValue();
        try {
          await sendOfflineTimeParameters();
          baseline.aktstunde = state.aktstunde;
          baseline.aktminute = state.aktminute;
          baseline.aktsekunde = state.aktsekunde;
          baseline.offlineMode = state.offlineMode;
          syncApplyButton();
          document.getElementById('manualTimePanel').classList.add('hidden');
          alert(`Zeit gesetzt: ${String(state.aktstunde).padStart(2, '0')}:${String(state.aktminute).padStart(2, '0')}:${String(state.aktsekunde).padStart(2, '0')}`);
        } catch (error) {
          alert(`Fehler: ${error.message}`);
        }
      });
    }

    function initWheels() {
      const nightFlowFrom = (startIndex) => {
        openWheelInputFlow([
          { wheel: wheels.nightOnHour, label: 'Einschaltzeit: Stunden eingeben', min: 0, max: 23, onCommit: (next) => { state.displayOnStunden = next; syncApplyButton(); } },
          { wheel: wheels.nightOnMin, label: 'Einschaltzeit: Minuten eingeben', min: 0, max: 59, onCommit: (next) => { state.displayOnMinuten = next; syncApplyButton(); } },
          { wheel: wheels.nightOffHour, label: 'Ausschaltzeit: Stunden eingeben', min: 0, max: 23, onCommit: (next) => { state.displayOffStunden = next; syncApplyButton(); } },
          { wheel: wheels.nightOffMin, label: 'Ausschaltzeit: Minuten eingeben', min: 0, max: 59, onCommit: (next) => { state.displayOffMinuten = next; syncApplyButton(); } }
        ], startIndex);
      };

      wheels.nightOnHour = createWheelPicker(document.getElementById('nightOnHour'), 23, state.displayOnStunden, (value) => {
        state.displayOnStunden = value;
        syncApplyButton();
      }, 'Einschaltzeit: Stunden eingeben', () => nightFlowFrom(0));
      wheels.nightOnMin = createWheelPicker(document.getElementById('nightOnMin'), 59, state.displayOnMinuten, (value) => {
        state.displayOnMinuten = value;
        syncApplyButton();
      }, 'Einschaltzeit: Minuten eingeben', () => nightFlowFrom(1));
      wheels.nightOffHour = createWheelPicker(document.getElementById('nightOffHour'), 23, state.displayOffStunden, (value) => {
        state.displayOffStunden = value;
        syncApplyButton();
      }, 'Ausschaltzeit: Stunden eingeben', () => nightFlowFrom(2));
      wheels.nightOffMin = createWheelPicker(document.getElementById('nightOffMin'), 59, state.displayOffMinuten, (value) => {
        state.displayOffMinuten = value;
        syncApplyButton();
      }, 'Ausschaltzeit: Minuten eingeben', () => nightFlowFrom(3));

      const alarmFlowFrom = (startIndex) => {
        openWheelInputFlow([
          { wheel: wheels.alarmHour, label: 'Wecker: Stunden eingeben', min: 0, max: 23, onCommit: (next) => { alarmUi.selectedHours = next; } },
          { wheel: wheels.alarmMin, label: 'Wecker: Minuten eingeben', min: 0, max: 59, onCommit: (next) => { alarmUi.selectedMinutes = next; } }
        ], startIndex);
      };

      wheels.alarmHour = createWheelPicker(document.getElementById('alarmHour'), 23, alarmUi.selectedHours, (value) => {
        alarmUi.selectedHours = value;
      }, 'Wecker: Stunden eingeben', () => alarmFlowFrom(0));
      wheels.alarmMin = createWheelPicker(document.getElementById('alarmMin'), 59, alarmUi.selectedMinutes, (value) => {
        alarmUi.selectedMinutes = value;
      }, 'Wecker: Minuten eingeben', () => alarmFlowFrom(1));

      const openTimerInputFlow = (startIndex) => {
        const sequence = [
          { wheel: wheels.timerHour, label: 'Timer: Stunden eingeben', max: 23 },
          { wheel: wheels.timerMin, label: 'Timer: Minuten eingeben', max: 59 },
          { wheel: wheels.timerSec, label: 'Timer: Sekunden eingeben', max: 59 }
        ];

        for (let i = startIndex; i < sequence.length; i += 1) {
          const step = sequence[i];
          const current = step.wheel.getValue();
          const next = promptWheelValue(step.label, 0, step.max, current);
          if (next === null) return;
          step.wheel.setValue(next);
        }
      };

      wheels.timerHour = createWheelPicker(document.getElementById('timerHour'), 23, state.timerDurationStunden, () => {}, 'Timer: Stunden eingeben', () => openTimerInputFlow(0));
      wheels.timerMin = createWheelPicker(document.getElementById('timerMin'), 59, state.timerDurationMinuten, () => {}, 'Timer: Minuten eingeben', () => openTimerInputFlow(1));
      wheels.timerSec = createWheelPicker(document.getElementById('timerSec'), 59, state.timerDurationSekunden, () => {}, 'Timer: Sekunden eingeben', () => openTimerInputFlow(2));

      const openOfflineInputFlow = (startIndex) => {
        const sequence = [
          { wheel: wheels.offlineHour, label: 'Aktuelle Uhrzeit: Stunden eingeben', max: 23 },
          { wheel: wheels.offlineMin, label: 'Aktuelle Uhrzeit: Minuten eingeben', max: 59 },
          { wheel: wheels.offlineSec, label: 'Aktuelle Uhrzeit: Sekunden eingeben', max: 59 }
        ];

        for (let i = startIndex; i < sequence.length; i += 1) {
          const step = sequence[i];
          const current = step.wheel.getValue();
          const next = promptWheelValue(step.label, 0, step.max, current);
          if (next === null) return;
          step.wheel.setValue(next);
        }
      };

      wheels.offlineHour = createWheelPicker(document.getElementById('offlineHour'), 23, state.aktstunde, () => {}, 'Aktuelle Uhrzeit: Stunden eingeben', () => openOfflineInputFlow(0));
      wheels.offlineMin = createWheelPicker(document.getElementById('offlineMin'), 59, state.aktminute, () => {}, 'Aktuelle Uhrzeit: Minuten eingeben', () => openOfflineInputFlow(1));
      wheels.offlineSec = createWheelPicker(document.getElementById('offlineSec'), 59, state.aktsekunde, () => {}, 'Aktuelle Uhrzeit: Sekunden eingeben', () => openOfflineInputFlow(2));
    }

    function updateAllUi() {
      applyLayoutMode();
      updatePowerButtonUI();
      updateConnectionUI();
      updateSliderUI();
      updateColorSelection();
      updateNightModeUI();
      updateOfflineModeUI();
      refreshAlarmUI();
      refreshTimerUI();
      syncApplyButton();
    }

    async function hydrateFromEsp() {
      try {
        const data = await fetchParameters();
        state.powerOn = intFrom(data.powerOn, state.powerOn);
        state.loginSaved = intFrom(data.LoginSaved ?? data.loginSaved, state.loginSaved);
        state.isConnected = state.loginSaved;
        state.ssid = data.ssid ?? state.ssid;
        state.password = data.password ?? state.password;
        state.brightness = intFrom(data.brightness, state.brightness);
        state.colorRed = intFrom(data.RGBValueRed, state.colorRed);
        state.colorGreen = intFrom(data.RGBValueGreen, state.colorGreen);
        state.colorBlue = intFrom(data.RGBValueBlue, state.colorBlue);
        state.enableNightMode = intFrom(data.EnableNightMode, state.enableNightMode);
        state.displayOnStunden = intFrom(data.displayOnStunden, state.displayOnStunden);
        state.displayOnMinuten = intFrom(data.displayOnMinuten, state.displayOnMinuten);
        state.displayOffStunden = intFrom(data.displayOffStunden, state.displayOffStunden);
        state.displayOffMinuten = intFrom(data.displayOffMinuten, state.displayOffMinuten);
        state.alarmEnable = intFrom(data.alarmEnable, state.alarmEnable);
        state.alarmTimeStunden = intFrom(data.alarmTimeStunden, state.alarmTimeStunden);
        state.alarmTimeMinuten = intFrom(data.alarmTimeMinuten, state.alarmTimeMinuten);
        state.timerEnable = intFrom(data.timerEnable, state.timerEnable);
        state.timerDurationStunden = intFrom(data.timerDurationStunden, state.timerDurationStunden);
        state.timerDurationMinuten = intFrom(data.timerDurationMinuten, state.timerDurationMinuten);
        state.timerDurationSekunden = intFrom(data.timerDurationSekunden, state.timerDurationSekunden);
        state.timerAusloesungStunden = intFrom(data.timerAusloesungStunden, state.timerAusloesungStunden);
        state.timerAusloesungMinuten = intFrom(data.timerAusloesungMinuten, state.timerAusloesungMinuten);
        state.timerAusloesungSekunden = intFrom(data.timerAusloesungSekunden, state.timerAusloesungSekunden);
        state.offlineMode = intFrom(data.offlineMode, state.offlineMode);
        // Speichere UTC-Zeit (vom API)
        const utcHour = intFrom(data.aktstunde, state.aktstunde);
        const utcMin = intFrom(data.aktminute, state.aktminute);
        const utcSec = intFrom(data.aktsekunde, state.aktsekunde);
        state.utcx = intFrom(data.utcx, state.utcx);
        
        // Konvertiere UTC zu lokaler Zeit für die Anzeige
        let localHour = utcHour + state.utcx;
        if (localHour >= 24) {
          localHour -= 24;
        }
        
        // Speichere die lokale Zeit in state für die UI-Anzeige
        state.aktstunde = localHour;
        state.aktminute = utcMin;
        state.aktsekunde = utcSec;
        
        wheels.nightOnHour.setValue(state.displayOnStunden);
        wheels.nightOnMin.setValue(state.displayOnMinuten);
        wheels.nightOffHour.setValue(state.displayOffStunden);
        wheels.nightOffMin.setValue(state.displayOffMinuten);
        if (state.alarmEnable === 1) {
          alarmUi.selectedHours = state.alarmTimeStunden;
          alarmUi.selectedMinutes = state.alarmTimeMinuten;
        } else {
          alarmUi.selectedHours = 7;
          alarmUi.selectedMinutes = 0;
        }
        alarmUi.isFinished = false;
        wheels.alarmHour.setValue(alarmUi.selectedHours);
        wheels.alarmMin.setValue(alarmUi.selectedMinutes);
        // Zeige die lokale Zeit an
        wheels.offlineHour.setValue(state.aktstunde);
        wheels.offlineMin.setValue(state.aktminute);
        wheels.offlineSec.setValue(state.aktsekunde);
        setBaselineFromState();
        updateAllUi();
      } catch (error) {
        console.error(error);
      }
    }

    async function init() {
      initWheels();
      initColorPicker();
      setupEventListeners();
      updateAllUi();
      await hydrateFromEsp();
    }

    document.addEventListener('DOMContentLoaded', init);
  </script>
</body>
</html>
)WCLOCK_HTML";

const char NotFoundHTML[] =  R"(<!DOCTYPE html>
<html lang="de">
<head>
    <meta charset="UTF-8">
    <meta http-equiv="X-UA-Compatible" content="IE=edge">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
      .background{
        background-color: rgb(190, 190, 190);
        font-family: Arial;
      }
      .header{
        text-align: center;
        height: 50px;
        width: 100%;
        margin-top: 60px;
      }
    </style>
    <title>404 Not Found</title>
</head>
<body class="background">

    <div class="header">
        <h2>404 Not Found</h2>
        <p>Die WordClock ist verwirrt und kann deine Anfrage leider nicht beantworten.</p>
    </div>

</body>
</html>)";


const char SavedHTML[] =  R"(<!DOCTYPE html>
<html lang="de">
<head>
    <meta charset="UTF-8">
    <meta http-equiv="X-UA-Compatible" content="IE=edge">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
      .background{
        background-color: rgb(190, 190, 190);
        font-family: Arial;
      }

      .header{
        text-align: center;
        height: 50px;
        width: 100%;
        margin-top: 60px;
      }
    </style>
    <title>Login Saved</title>
</head>
<body class="background">

    <div class="header">
        <h2>Fast geschafft!</h2>
        <p>Du musst die WordClock nur noch neu starten.</p>
    </div>

</body>
</html>)";

#endif