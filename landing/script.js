(function () {
  "use strict";

  const nav = document.getElementById("nav");
  const navToggle = document.getElementById("nav-toggle");
  const navMenu = document.getElementById("nav-menu");
  const githubLink = document.getElementById("github-link");
  const downloadLink = document.getElementById("download-link");
  const downloadLabel = document.getElementById("download-label");
  const downloadNote = document.getElementById("download-note");
  const releaseVersion = document.getElementById("release-version");
  const repoStars = document.getElementById("repo-stars");

  const repo = document.documentElement.dataset.repo;
  const repoApi = repo ? repo.replace("https://github.com/", "https://api.github.com/repos/") : null;

  function setRepoLinks(href) {
    if (!href) {
      return;
    }
    document.querySelectorAll(
      "#github-link, #nav-github-link, #cta-repo-link, #repo-card-link, #repo-source-link, #footer-github-link"
    ).forEach((el) => {
      if (el) {
        el.href = href;
      }
    });
    const releases = `${href}/releases`;
    document.querySelectorAll("#repo-releases-link, #footer-releases-link").forEach((el) => {
      if (el) {
        el.href = releases;
      }
    });
    const issues = `${href}/issues`;
    const issuesLink = document.getElementById("footer-issues-link");
    if (issuesLink) {
      issuesLink.href = issues;
    }
  }

  if (repo) {
    setRepoLinks(repo);
  }

  function pickReleaseAsset(assets) {
    if (!assets || !assets.length) {
      return null;
    }
    return (
      assets.find((a) => /DayZServerManager-win64\.zip$/i.test(a.name)) ||
      assets.find((a) => /DayZServerManager\.exe$/i.test(a.name)) ||
      assets[0]
    );
  }

  async function loadGithubMeta() {
    if (!repoApi) {
      return;
    }

    try {
      const [repoRes, releaseRes] = await Promise.all([
        fetch(`${repoApi}`, { headers: { Accept: "application/vnd.github+json" } }),
        fetch(`${repoApi}/releases/latest`, { headers: { Accept: "application/vnd.github+json" } }),
      ]);

      if (repoRes.ok) {
        const repoData = await repoRes.json();
        if (repoStars && typeof repoData.stargazers_count === "number") {
          repoStars.textContent = `${repoData.stargazers_count.toLocaleString()} stars`;
        }
      }

      if (releaseRes.ok) {
        const release = await releaseRes.json();
        const asset = pickReleaseAsset(release.assets);

        if (releaseVersion) {
          releaseVersion.textContent = release.tag_name || release.name || "Latest release";
        }
        if (downloadLabel && release.tag_name) {
          downloadLabel.textContent = `Download ${release.tag_name} — Windows`;
        }
        if (asset && downloadLink) {
          downloadLink.href = asset.browser_download_url;
          downloadLink.removeAttribute("download");
          if (downloadNote) {
            downloadNote.textContent = `Downloads ${asset.name} from GitHub Releases (${release.tag_name}). Or clone the repo and run build.bat with Visual Studio 2022.`;
          }
        }
        return;
      }

      if (releaseVersion) {
        releaseVersion.textContent = "No release yet — build from source";
      }
      if (downloadNote) {
        downloadNote.textContent =
          "No GitHub Release published yet. Clone the repository and run build.bat, or watch the repo for the first tagged release.";
      }
    } catch {
      if (releaseVersion) {
        releaseVersion.textContent = "View releases on GitHub";
      }
    }
  }

  /* Prefer local exe when opened from a dev checkout */
  if (downloadLink) {
    const localExe = new URL("../DayZServerManager.exe", window.location.href).href;
    if (window.location.protocol === "file:") {
      downloadLink.href = localExe;
      downloadLink.setAttribute("download", "");
      if (downloadLabel) {
        downloadLabel.textContent = "Download — local build";
      }
      if (releaseVersion) {
        releaseVersion.textContent = "Local build in repo";
      }
    } else {
      fetch(localExe, { method: "HEAD" })
        .then((r) => {
          if (r.ok) {
            downloadLink.href = localExe;
            downloadLink.setAttribute("download", "");
            if (downloadLabel) {
              downloadLabel.textContent = "Download — local build";
            }
          } else {
            loadGithubMeta();
          }
        })
        .catch(() => {
          loadGithubMeta();
        });
    }
  } else {
    loadGithubMeta();
  }

  function closeNavMenu() {
    if (!navMenu || !navToggle) {
      return;
    }
    navMenu.classList.remove("open");
    navToggle.setAttribute("aria-expanded", "false");
    navToggle.setAttribute("aria-label", "Open menu");
  }

  if (navToggle && navMenu) {
    navToggle.addEventListener("click", () => {
      const open = navMenu.classList.toggle("open");
      navToggle.setAttribute("aria-expanded", open ? "true" : "false");
      navToggle.setAttribute("aria-label", open ? "Close menu" : "Open menu");
    });

    navMenu.querySelectorAll("a").forEach((link) => {
      link.addEventListener("click", closeNavMenu);
    });
  }

  /* Sticky nav */
  if (nav) {
    function onScroll() {
      if (window.scrollY > 40) {
        nav.classList.add("scrolled");
      } else {
        nav.classList.remove("scrolled");
      }
    }
    window.addEventListener("scroll", onScroll, { passive: true });
    onScroll();
  }

  /* Scroll reveal */
  const revealEls = document.querySelectorAll(".reveal");
  const prefersReducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  if (prefersReducedMotion) {
    revealEls.forEach((el) => el.classList.add("visible"));
  } else {
    const observer = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (entry.isIntersecting) {
            entry.target.classList.add("visible");
          }
        });
      },
      { threshold: 0.12, rootMargin: "0px 0px -40px 0px" }
    );
    revealEls.forEach((el) => observer.observe(el));

    requestAnimationFrame(() => {
      document.querySelectorAll(".hero .reveal, .hero-visual.reveal").forEach((el) => {
        el.classList.add("visible");
      });
    });
  }

  /* Screenshot gallery tabs */
  const shotMeta = {
    dashboard: {
      src: "assets/screenshot-dashboard.png",
      alt: "Dashboard tab with server online status, player count, and connect addresses",
      caption: "Dashboard — live status & connect",
    },
    workshop: {
      src: "assets/screenshot-workshop.png",
      alt: "Steam Workshop tab with mod list, link controls, and browse and add",
      caption: "Workshop — link mods from Steam",
    },
    settings: {
      src: "assets/screenshot-settings.png",
      alt: "Server Settings tab with hostname, ports, loot multiplier, and gameplay options",
      caption: "Settings — hostname, loot & gameplay",
    },
    "activity-log": {
      src: "assets/screenshot-activity-log.png",
      alt: "Activity Log tab showing server launch output and mod load order",
      caption: "Activity Log — launch diagnostics",
    },
  };

  const shotMain = document.getElementById("screenshot-main");
  const shotCaption = document.getElementById("screenshot-caption");
  const shotTabs = document.querySelectorAll(".screenshot-tab");

  shotTabs.forEach((tab) => {
    tab.addEventListener("click", () => {
      const key = tab.dataset.shot;
      const meta = shotMeta[key];
      if (!meta || !shotMain) {
        return;
      }
      shotTabs.forEach((t) => {
        const active = t === tab;
        t.classList.toggle("active", active);
        t.setAttribute("aria-selected", active ? "true" : "false");
      });
      shotMain.src = meta.src;
      shotMain.alt = meta.alt;
      if (shotCaption) {
        shotCaption.textContent = meta.caption;
      }
    });
  });

  /* Ambient particles */
  const canvas = document.getElementById("particles");
  if (!canvas || prefersReducedMotion) {
    return;
  }

  const ctx = canvas.getContext("2d");
  if (!ctx) {
    return;
  }

  let w = 0;
  let h = 0;
  const particles = [];
  const COUNT = 48;

  function resize() {
    w = canvas.width = window.innerWidth;
    h = canvas.height = window.innerHeight;
  }

  function initParticles() {
    particles.length = 0;
    for (let i = 0; i < COUNT; i++) {
      particles.push({
        x: Math.random() * w,
        y: Math.random() * h,
        r: Math.random() * 1.8 + 0.4,
        vx: (Math.random() - 0.5) * 0.15,
        vy: -Math.random() * 0.25 - 0.05,
        a: Math.random() * 0.35 + 0.1,
      });
    }
  }

  function draw() {
    ctx.clearRect(0, 0, w, h);
    for (const p of particles) {
      p.x += p.vx;
      p.y += p.vy;
      if (p.y < -10) {
        p.y = h + 10;
        p.x = Math.random() * w;
      }
      if (p.x < -10) p.x = w + 10;
      if (p.x > w + 10) p.x = -10;

      ctx.beginPath();
      ctx.arc(p.x, p.y, p.r, 0, Math.PI * 2);
      ctx.fillStyle = `rgba(255, 120, 40, ${p.a})`;
      ctx.fill();
    }
    requestAnimationFrame(draw);
  }

  window.addEventListener("resize", () => {
    resize();
    initParticles();
  });
  resize();
  initParticles();
  draw();
})();
