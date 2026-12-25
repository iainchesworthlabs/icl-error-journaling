---
template: marketing.html
title: Downloads
title_tag: "Downloads: Field Test"
description: "Get Field Test for iPhone, iPad, Mac, Windows and Linux: the system requirements, how to install it, and how to examine a download."
---
<section class="ft-head"><div class="icl-wrap">
<h1>Downloads</h1>
<p class="icl-lead">Field Test is on the App Store for iPhone, iPad and Mac. For Windows and Linux, it is a free download from GitHub.</p>
</div></section>

<section class="ft-text">
<h2 id="app-store">iPhone, iPad and Mac</h2>
<p><a class="icl-button" href="https://apps.apple.com/app/id6833719819">Get it on the App Store</a></p>
<ul>
<li><strong>iPhone and iPad:</strong> iOS 18.0 or later.</li>
<li><strong>Mac:</strong> a Mac with Apple silicon, and macOS 14.4 or later.</li>
<li><strong>Price:</strong> 6.99 USD, one time. You buy the app one time for all three. The App Store shows the price in your country.</li>
</ul>

<h2 id="windows">Windows</h2>
<p><a class="icl-button" href="https://github.com/iainchesworthlabs/icl-error-journaling/releases/latest">Download for Windows from GitHub</a></p>
<ul>
<li><strong>System:</strong> Windows 10 (version 1809 or later) or Windows 11, on a computer with an x64 processor.</li>
<li><strong>Price:</strong> free.</li>
<li><strong>File:</strong> the file name starts with <code>FieldTest-</code>, contains <code>windows-x64</code> and ends with <code>.exe</code>.</li>
</ul>
<p>To install the app:</p>
<ol>
<li>Download the file. It is in the Assets list of the release.</li>
<li>Open the file. If Windows shows a warning, read <a href="#windows-warning">The Windows warning</a>.</li>
<li>Obey the instructions of the installer. The app is then in the Start menu.</li>
</ol>
<h3 id="windows-warning">The Windows warning</h3>
<p>The installer does not have a certificate that Windows knows. Thus, Windows can show the message "Windows protected your PC". Before you continue, <a href="#examine">examine the download</a>. If the result is correct, select <strong>More info</strong>, then <strong>Run anyway</strong>.</p>

<h2 id="linux">Linux</h2>
<p><a class="icl-button" href="https://github.com/iainchesworthlabs/icl-error-journaling/releases/latest">Download for Linux from GitHub</a></p>
<ul>
<li><strong>System:</strong> a 64-bit x86 computer, and glibc 2.39 or later. Ubuntu 24.04 and later versions have this.</li>
<li><strong>Price:</strong> free.</li>
<li><strong>File:</strong> the file name starts with <code>FieldTest-</code> and contains <code>linux-x64</code>.</li>
</ul>
<p>There are three files. Download the file for your system. Then use the command in the folder that contains the file. Replace <code>VERSION</code> with the version in the file name.</p>
<ul>
<li><strong>Ubuntu and Debian:</strong> <code>sudo apt install ./FieldTest-VERSION-linux-x64.deb</code></li>
<li><strong>Fedora:</strong> <code>sudo dnf install ./FieldTest-VERSION-linux-x64.rpm</code></li>
<li><strong>Other systems:</strong> <code>tar -xf FieldTest-VERSION-linux-x64.tar.gz</code>. Then start the <code>field-test</code> program in the <code>bin</code> folder.</li>
</ul>
<p>We install and start the <code>.deb</code> file on Ubuntu 24.04 for each release. We do not do this test with the other two files.</p>

<h2 id="update">Update or remove the app</h2>
<p>On iPhone, iPad and Mac, the App Store updates the app. On Windows and Linux, the app does not look for updates, because it does not use the internet. To update it, download the new version and install it. Your logs and your setup do not change.</p>
<p>If you remove the app from Windows or Linux, your logs and your setup stay on the computer. <a href="../privacy/#deleting-your-data">Privacy</a> tells you how to delete them.</p>

<h2 id="examine">Examine a download</h2>
<p>To make sure that we made the file, do one of these checks:</p>
<ul>
<li><strong>Checksum on Windows:</strong> in PowerShell, use <code>Get-FileHash -Algorithm SHA512 FILE</code>. Compare the result with the line for that file in <code>SHA512SUMS</code>, which is also in the Assets list.</li>
<li><strong>Checksum on Linux:</strong> use <code>sha512sum --check --ignore-missing SHA512SUMS</code>.</li>
<li><strong>Source of the file:</strong> with the GitHub command line program, use <code>gh attestation verify FILE --repo iainchesworthlabs/icl-error-journaling</code>. This shows that GitHub made the file from our source code.</li>
</ul>
<p>There is also a GPG signature of the checksums, <code>SHA512SUMS.asc</code>. The <a href="https://github.com/iainchesworthlabs/icl-error-journaling/blob/develop/docs/signing-key.asc">public key</a> is in the source code.</p>

<h2 id="donate">Donate</h2>
<p>The Windows and Linux versions are free. If you want to help with the cost of the work, you can donate. A donation does not add functions to the app.</p>
<ul>
<li><a href="https://github.com/sponsors/iainchesworthlabs">GitHub Sponsors</a></li>
<li><a href="https://buymeacoffee.com/iainchesworth">Buy Me a Coffee</a></li>
</ul>

<p>For the mouse, the keys and the location of your data, read <a href="../guide/computer/">Field Test on a computer</a>.</p>
</section>
