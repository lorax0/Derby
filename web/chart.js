function cssColour(name) {
  return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}

export class Chart {
  constructor(canvas) {
    this.canvas = canvas;
    this.context = canvas.getContext("2d");
    this.history = [];
  }

  clear() {
    this.history = [];
    this.draw();
  }

  push(stats) {
    const unhappy = stats.fans ? stats.unhappy / stats.fans : 0;
    this.history.push({ segregation: stats.segregation, unhappy });
    this.draw();
  }

  draw() {
    const { canvas, context: ctx, history } = this;
    const ratio = window.devicePixelRatio || 1;
    const width = canvas.clientWidth || 300;
    const height = canvas.clientHeight || 120;
    if (canvas.width !== Math.round(width * ratio)) {
      canvas.width = Math.round(width * ratio);
      canvas.height = Math.round(height * ratio);
    }
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
    ctx.clearRect(0, 0, width, height);

    const pad = { left: 30, right: 8, top: 8, bottom: 18 };
    const plotW = width - pad.left - pad.right;
    const plotH = height - pad.top - pad.bottom;
    const muted = cssColour("--muted");

    ctx.font = "10px system-ui, sans-serif";
    ctx.fillStyle = muted;
    ctx.strokeStyle = cssColour("--line");
    ctx.lineWidth = 1;
    ctx.textAlign = "right";
    ctx.textBaseline = "middle";
    for (const level of [0, 0.5, 1]) {
      const y = pad.top + plotH * (1 - level);
      ctx.beginPath();
      ctx.moveTo(pad.left, Math.round(y) + 0.5);
      ctx.lineTo(width - pad.right, Math.round(y) + 0.5);
      ctx.stroke();
      ctx.fillText(`${level * 100}%`, pad.left - 4, y);
    }

    const years = Math.max(10, history.length - 1);
    ctx.textAlign = "left";
    ctx.textBaseline = "alphabetic";
    ctx.fillStyle = cssColour("--text");
    ctx.fillText("segregation", pad.left + 4, height - 4);
    ctx.fillStyle = cssColour("--unhappy");
    ctx.fillText("unhappy", pad.left + 72, height - 4);
    ctx.fillStyle = muted;
    ctx.textAlign = "right";
    ctx.fillText(`${years} years`, width - pad.right, height - 4);

    const line = (key, colour) => {
      if (history.length === 0) return;
      ctx.strokeStyle = colour;
      ctx.lineWidth = 2;
      ctx.lineJoin = "round";
      ctx.beginPath();
      history.forEach((point, year) => {
        const x = pad.left + (plotW * year) / years;
        const y = pad.top + plotH * (1 - point[key]);
        if (year === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
    };
    line("unhappy", cssColour("--unhappy"));
    line("segregation", cssColour("--text"));
  }
}
